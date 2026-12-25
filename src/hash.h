/* BCrypt: MD5, SHA-1, SHA-256 e HMAC. Os dados sao acumulados e o resumo sai no Finish */
typedef struct { int alg, hmac, usado; u8 *d; u64 n, cap; u8 chave[64]; } Hash;
static Hash hashes[64];
static unsigned rl(unsigned x, int n) { return x << n | x >> (32 - n); }
static int resumo(int alg, const u8 *m, u64 n, u8 *out) {   /* 1 = MD5, 2 = SHA1, 3 = SHA256 */
    static const unsigned K[64] = {0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    static const unsigned T[64] = {0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391};
    static const u8 S[16] = {7,12,17,22,5,9,14,20,4,11,16,23,6,10,15,21};
    unsigned h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    if (alg != 3) { h[0] = 0x67452301; h[1] = 0xefcdab89; h[2] = 0x98badcfe; h[3] = 0x10325476; h[4] = 0xc3d2e1f0; }
    u64 tot = ((n + 8) / 64 + 1) * 64;
    for (u64 o = 0; o < tot; o += 64) { u8 bl[64]; unsigned w[80];
        for (int i = 0; i < 64; i++) { u64 p = o + i; bl[i] = p < n ? m[p] : p == n ? 0x80 : 0; if (p >= tot - 8) { int k = p - (tot - 8); bl[i] = (n * 8) >> (8 * (alg == 1 ? k : 7 - k)); } }
        for (int i = 0; i < 16; i++) { const u8 *b = bl + 4*i; w[i] = alg == 1 ? (unsigned)b[3]<<24 | b[2]<<16 | b[1]<<8 | b[0] : (unsigned)b[0]<<24 | b[1]<<16 | b[2]<<8 | b[3]; }
        unsigned a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], j = h[7];
        if (alg == 1) { for (int i = 0; i < 64; i++) { unsigned F = i < 16 ? (b&c)|(~b&d) : i < 32 ? (d&b)|(~d&c) : i < 48 ? b^c^d : c^(b|~d); int k = i < 16 ? i : i < 32 ? (5*i+1)&15 : i < 48 ? (3*i+5)&15 : (7*i)&15;
                unsigned t = d; d = c; c = b; b += rl(a + F + T[i] + w[k], S[i/16*4 + i%4]); a = t; } }
        else if (alg == 2) { for (int i = 16; i < 80; i++) w[i] = rl(w[i-3]^w[i-8]^w[i-14]^w[i-16], 1);
            for (int i = 0; i < 80; i++) { unsigned F = i < 20 ? (b&c)|(~b&d) : i < 40 || i >= 60 ? b^c^d : (b&c)|(b&d)|(c&d), k = i < 20 ? 0x5a827999 : i < 40 ? 0x6ed9eba1 : i < 60 ? 0x8f1bbcdc : 0xca62c1d6;
                unsigned t = rl(a,5) + F + e + k + w[i]; e = d; d = c; c = rl(b,30); b = a; a = t; } }
        else { for (int i = 16; i < 64; i++) w[i] = w[i-16] + (rl(w[i-15],25)^rl(w[i-15],14)^(w[i-15]>>3)) + w[i-7] + (rl(w[i-2],15)^rl(w[i-2],13)^(w[i-2]>>10));
            for (int i = 0; i < 64; i++) { unsigned t1 = j + (rl(e,26)^rl(e,21)^rl(e,7)) + ((e&f)^(~e&g)) + K[i] + w[i], t2 = (rl(a,30)^rl(a,19)^rl(a,10)) + ((a&b)^(a&c)^(b&c));
                j = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2; } }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; if (alg == 3) { h[5] += f; h[6] += g; h[7] += j; } }
    int len = alg == 1 ? 16 : alg == 2 ? 20 : 32;
    for (int i = 0; i < len; i++) out[i] = h[i/4] >> (8 * (alg == 1 ? i%4 : 3 - i%4));
    return len;
}
static void hash_juntar(Hash *h, const u8 *p, u64 n) { if (h->n + n > h->cap) { h->cap = (h->n + n) * 2 + 256; u8 *q = calloc(1, h->cap); __builtin_memcpy(q, h->d, h->n); free(h->d); h->d = q; } __builtin_memcpy(h->d + h->n, p, n); h->n += n; }
static int hash_fim(Hash *h, u8 *out) {
    if (!h->hmac) return resumo(h->alg, h->d, h->n, out);
    u8 *t = calloc(1, 64 + h->n + 64), in[32]; for (int i = 0; i < 64; i++) t[i] = h->chave[i] ^ 0x36; __builtin_memcpy(t + 64, h->d, h->n);
    int k = resumo(h->alg, t, 64 + h->n, in); for (int i = 0; i < 64; i++) t[i] = h->chave[i] ^ 0x5c; __builtin_memcpy(t + 64, in, k); k = resumo(h->alg, t, 64 + k, out); free(t); return k;
}
