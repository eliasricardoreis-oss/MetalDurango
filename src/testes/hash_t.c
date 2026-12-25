#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
typedef unsigned char u8; typedef unsigned long long u64;
#include "../hash.h"
int main(void) { u8 o[32]; assert(resumo(1,(u8*)"abc",3,o)==16 && o[0]==0x90 && o[15]==0x72); resumo(2,(u8*)"abc",3,o); assert(o[0]==0xa9 && o[19]==0x9d); resumo(3,(u8*)"abc",3,o); assert(o[0]==0xba && o[31]==0xad); puts("hash OK"); }
