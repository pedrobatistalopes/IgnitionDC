#include <string.h>
#include "save_codec.h"
size_t dc_save_pack(const uint8_t *src, size_t len, uint8_t *dst, size_t cap)
{
    size_t i=0,o=0;
    while (i<len) {
        size_t run=1,start;
        while (i+run<len && run<128 && src[i+run]==src[i]) run++;
        if (run>=3) {
            if (o+2>cap) return 0;
            dst[o++]=0x80|(run-1); dst[o++]=src[i]; i+=run;
        } else {
            start=i;
            do {
                i++;
                run=1;
                while (i+run<len && run<3 && src[i+run]==src[i]) run++;
            } while (i<len && i-start<128 && run<3);
            if (o+1+i-start>cap) return 0;
            dst[o++]=(uint8_t)(i-start-1);
            memcpy(dst+o,src+start,i-start); o+=i-start;
        }
    }
    return o;
}
int dc_save_unpack(const uint8_t *src, size_t len, uint8_t *dst, size_t expected)
{
    size_t i=0,o=0;
    while(i<len) {
        unsigned op=src[i++]; size_t n=(op&127)+1;
        if(n>expected-o) return 0;
        if(op&128) {
            if(i==len) return 0;
            memset(dst+o,src[i++],n);
        } else {
            if(n>len-i) return 0;
            memcpy(dst+o,src+i,n); i+=n;
        }
        o+=n;
    }
    return o==expected;
}
uint32_t dc_save_checksum(const uint8_t *src, size_t len)
{
    uint32_t hash=2166136261u;
    while(len--) hash=(hash^*src++)*16777619u;
    return hash;
}
