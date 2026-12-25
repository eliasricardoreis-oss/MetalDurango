/* msl.h: DXBC (SM4/5, subconjunto) -> Metal Shading Language */
typedef unsigned int u32;
#ifndef _STDIO_H
extern int snprintf(char*, unsigned long, const char*, ...); extern int memcmp(const void*, const void*, unsigned long);
#endif
static char msl[65536]; static int mn, erro;
#define P(...) (mn += snprintf(msl+mn, sizeof msl-mn, __VA_ARGS__))
static const u32 *fonte(const u32 *p, char *out) {
    u32 t = *p++, mod = 0, tipo = t>>12&255, modo = t>>2&3, n = t&3, ix[3] = {0}; char sw[5] = "xyzw", b[128];
    if (t>>31) { u32 x = *p++; mod = x>>6&255; }
    for (int i = 0; i < 4; i++) sw[i] = "xyzw"[modo==1 ? t>>(4+2*i)&3 : modo==2 ? t>>4&3 : i];
    if (tipo == 4) { u32 v[4]; for (int i = 0; i < 4; i++) v[i] = n==2 ? p[i] : p[0]; p += n==2 ? 4 : 1;
        snprintf(b, sizeof b, "as_type<float4>(uint4(%uu,%uu,%uu,%uu))", v[0], v[1], v[2], v[3]); }
    else { for (u32 d = 0; d < (t>>20&3); d++) { if (t>>(22+3*d)&7) erro = 1; ix[d] = *p++; }
        if (tipo == 8 && ix[0] > 3) erro = 1; if (tipo == 8) snprintf(b, sizeof b, "cb%u[%u].%s", ix[0], ix[1], sw);
        else { if (tipo > 2) erro = 1; snprintf(b, sizeof b, "%c[%u].%s", "rvo"[tipo%3], ix[0], sw); } }
    snprintf(out, 160, "%s%s%s%s", mod&1 ? "-" : "", mod&2 ? "abs(" : "", b, mod&2 ? ")" : "");
    return p;
}
static const char *traduzir(const unsigned char *d, int vs) {
    const u32 *h = (const u32*)d, *p = 0, *fim = 0; const unsigned char *isg = 0, *osg = 0; mn = erro = 0;
    for (u32 i = 0; i < h[7]; i++) { const unsigned char *c = d + h[8+i];
        if (!memcmp(c,"SHDR",4) || !memcmp(c,"SHEX",4)) { p = (const u32*)(c+16); fim = (const u32*)(c+8) + ((const u32*)(c+8))[1]; }
        if (!memcmp(c,"ISGN",4)) isg = c+8; if (!memcmp(c,"OSGN",4)) osg = c+8; }
    if (!p || !isg || !osg) return 0;
    const u32 *in = (const u32*)isg, *ou = (const u32*)osg;
#define SIS(s,i) s[2+(i)*6+2]
#define REG(s,i) s[2+(i)*6+4]
    P("#include <metal_stdlib>\nusing namespace metal;\nstruct E {\n");
    for (u32 i = 0; i < in[0]; i++) if (vs) P("float4 v%u [[attribute(%u)]];\n", REG(in,i), REG(in,i));
        else if (SIS(in,i) == 1) P("float4 v%u [[position]];\n", REG(in,i)); else P("float4 v%u [[user(r%u)]];\n", REG(in,i), REG(in,i));
    P("};\nstruct S {\n");
    for (u32 i = 0; i < ou[0]; i++) if (!vs) P("float4 o%u [[color(%u)]];\n", REG(ou,i), REG(ou,i));
        else if (SIS(ou,i) == 1) P("float4 o%u [[position]];\n", REG(ou,i)); else P("float4 o%u [[user(r%u)]];\n", REG(ou,i), REG(ou,i));
    P("};\n%s S %s(E in [[stage_in]]%s%s) {\nfloat4 r[32]={}, v[16]={}, o[16]={};\n", vs?"vertex":"fragment", vs?"vmain":"pmain", vs ? "" : ", texture2d<float> t0 [[texture(0)]], texture2d<float> t1 [[texture(1)]], texture2d<float> t2 [[texture(2)]], texture2d<float> t3 [[texture(3)]], sampler s0 [[sampler(0)]], sampler s1 [[sampler(1)]], sampler s2 [[sampler(2)]], sampler s3 [[sampler(3)]]",
      ", constant float4 *cb0 [[buffer(1)]], constant float4 *cb1 [[buffer(2)]], constant float4 *cb2 [[buffer(3)]], constant float4 *cb3 [[buffer(4)]]");
    for (u32 i = 0; i < in[0]; i++) P("v[%u] = in.v%u;\n", REG(in,i), REG(in,i));
    while (p < fim) {
        u32 t = *p, op = t&2047, len = op==53 ? p[1] : t>>24&127; if (!len) break;
        const u32 *q = p+1; if (t>>31 && op != 53) while (*q++>>31);
        if (op == 62) { P("{ S s;\n"); for (u32 i = 0; i < ou[0]; i++) P("s.o%u = o[%u];\n", REG(ou,i), REG(ou,i)); P("return s; }\n"); }
        else if (op == 13) { char a[160]; fonte(q, a); P("if (as_type<uint4>(float4(%s)).x %s 0) discard_fragment();\n", a, t>>18&1 ? "!=" : "=="); }
        else if (op == 18) P("} else {\n"); else if (op == 21) P("}\n");
        else if (op == 31) { char a[160]; fonte(q, a); P("if (as_type<uint4>(float4(%s)).x %s 0) {\n", a, t>>18&1 ? "!=" : "=="); }
        else if (op == 53 || op == 58 || (op >= 88 && op <= 106)) ;
        else {
            u32 dt = *q++, mask = dt>>4&15, tipo = dt>>12&255, reg = *q++; char m[5] = {0}, a[160] = "", b[160] = "", c[160] = "", e[600];
            for (int i = 0, k = 0; i < 4; i++) if (mask>>i&1) m[k++] = "xyzw"[i];
            int am = op == 69 || op == 72 || op == 74; unsigned tn = 0, sn = 0; char sw[5] = "xyzw";
            q = fonte(q, a);
            if (am) { u32 rt = *q++; if (rt>>31) q++; tn = *q++; for (int i = 0; i < 4; i++) sw[i] = "xyzw"[rt>>(4+2*i)&3]; q++; sn = *q++; if (op != 69) q = fonte(q, b); if (tn > 3 || sn > 3) erro = 1; }
            else { if (q < p+len) q = fonte(q, b); if (q < p+len) q = fonte(q, c); }
#define U "as_type<uint4>(float4(%1$s))"
#define V "as_type<uint4>(float4(%2$s))"
#define CMP(o) "as_type<float4>(select(uint4(0),uint4(~0u),(%1$s)" o "(%2$s)))"
            const char *f = op==0?"(%1$s)+(%2$s)":op==14?"(%1$s)/(%2$s)":op==56?"(%1$s)*(%2$s)":op==50?"(%1$s)*(%2$s)+(%3$s)":
              op==15?"float4(dot((%1$s).xy,(%2$s).xy))":op==16?"float4(dot((%1$s).xyz,(%2$s).xyz))":op==17?"float4(dot(%1$s,%2$s))":op==54?"%1$s":op==51?"min(%1$s,%2$s)":op==52?"max(%1$s,%2$s)":
              op==75?"sqrt(%1$s)":op==68?"rsqrt(%1$s)":op==26?"fract(%1$s)":op==25?"exp2(%1$s)":op==47?"log2(%1$s)":op==64?"rint(%1$s)":op==65?"floor(%1$s)":op==66?"ceil(%1$s)":op==67?"trunc(%1$s)":
              op==24?CMP("=="):op==29?CMP(">="):op==49?CMP("<"):op==57?CMP("!="):op==1?"as_type<float4>(" U "&" V ")":op==60?"as_type<float4>(" U "|" V ")":
              op==55?"select(float4(%3$s),float4(%2$s)," U "!=uint4(0))":op==27?"as_type<float4>(int4(%1$s))":op==43?"float4(as_type<int4>(float4(%1$s)))":op==86?"float4(" U ")":
              op==30?"as_type<float4>(" U "+" V ")":am?"t":0;
            if (!f || tipo > 2) { erro = 1; break; }
            if (am) snprintf(e, sizeof e, "t%u.sample(s%u,(%s).xy%s%s%s).%s", tn, sn, a, op==72 ? ",level((" : op==74 ? ",bias((" : "", op==69 ? "" : b, op==69 ? "" : ").x)", sw); else snprintf(e, sizeof e, f, a, b, c);
            P("%c[%u].%s = %s(float4(%s)).%s;\n", "r?o"[tipo], reg, m, t>>13&1 ? "saturate" : "", e, m);
        }
        p += len;
    }
    P("}\n"); return erro ? 0 : msl;
}
