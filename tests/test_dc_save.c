/* Compact VMU codec: random round trips, capacity bounds and corrupt streams. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../platforms/dreamcast/save_codec.h"
static unsigned char raw[1444],packed[1500],decoded[1444];
int main(void)
{
    unsigned seed=37;
    for(int test=0;test<1000;test++) {
        for(unsigned i=0;i<sizeof(raw);i++) {
            seed=seed*1664525u+1013904223u;
            raw[i]=test==0?0:test==1?255:test%3==0?(seed>>24):i%17<12?0:seed>>24;
        }
        size_t n=dc_save_pack(raw,sizeof(raw),packed,sizeof(packed));
        assert(n && n<sizeof(packed));
        assert(dc_save_unpack(packed,n,decoded,sizeof(decoded)));
        assert(!memcmp(raw,decoded,sizeof(raw)));
        assert(dc_save_checksum(raw,sizeof(raw))==dc_save_checksum(decoded,sizeof(decoded)));
        assert(!dc_save_unpack(packed,n-1,decoded,sizeof(decoded)));
        assert(!dc_save_unpack(packed,n,decoded,sizeof(decoded)-1));
        assert(!dc_save_pack(raw,sizeof(raw),packed,1));
    }
    unsigned char missing_run[]={0x80},too_long[]={0xff,0};
    assert(!dc_save_unpack(missing_run,1,decoded,sizeof(decoded)));
    assert(!dc_save_unpack(too_long,2,decoded,1));
    assert(!dc_save_unpack(packed,0,decoded,sizeof(decoded)));
    puts("test_dc_save: 1000 round trips and corruption checks passed");
}
