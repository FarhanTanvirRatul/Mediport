/* Compact RFC 1321 MD5 implementation for coursework compatibility. */
#include "md5.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#define ROTL(x,n) (((x) << (n)) | ((x) >> (32-(n))))
static const uint32_t K[64] = {
0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,
0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,
0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,
0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,
0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,
0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391};
static const unsigned S[64]={7,12,17,22,7,12,17,22,7,12,17,22,7,12,17,22,5,9,14,20,5,9,14,20,5,9,14,20,5,9,14,20,4,11,16,23,4,11,16,23,4,11,16,23,4,11,16,23,6,10,15,21,6,10,15,21,6,10,15,21,6,10,15,21};
static void transform(uint32_t st[4], const unsigned char b[64]) {
 uint32_t m[16],a=st[0],bb=st[1],c=st[2],d=st[3],f,g,tmp; int i;
 for(i=0;i<16;i++) m[i]=(uint32_t)b[i*4]|((uint32_t)b[i*4+1]<<8)|((uint32_t)b[i*4+2]<<16)|((uint32_t)b[i*4+3]<<24);
 for(i=0;i<64;i++){
  if(i<16){f=(bb&c)|(~bb&d);g=i;} else if(i<32){f=(d&bb)|(~d&c);g=(5*i+1)%16;} else if(i<48){f=bb^c^d;g=(3*i+5)%16;} else {f=c^(bb|~d);g=(7*i)%16;}
  tmp=d; d=c; c=bb; bb=bb+ROTL(a+f+K[i]+m[g],S[i]); a=tmp;
 }
 st[0]+=a;st[1]+=bb;st[2]+=c;st[3]+=d;
}
void md5HashPassword(const char *input, char output[33]) {
 uint32_t st[4]={0x67452301,0xefcdab89,0x98badcfe,0x10325476};
 unsigned char block[64]; size_t len=strlen(input), i=0, rem; uint64_t bits=(uint64_t)len*8; int j;
 while(len-i>=64){transform(st,(const unsigned char*)input+i);i+=64;}
 rem=len-i; memset(block,0,64); memcpy(block,input+i,rem); block[rem]=0x80;
 if(rem>=56){transform(st,block);memset(block,0,64);} 
 for(j=0;j<8;j++) block[56+j]=(unsigned char)(bits>>(8*j));
 transform(st,block);
 for(j=0;j<4;j++) sprintf(output+j*8,"%02x%02x%02x%02x",st[j]&255,(st[j]>>8)&255,(st[j]>>16)&255,(st[j]>>24)&255);
 output[32]='\0';
}
