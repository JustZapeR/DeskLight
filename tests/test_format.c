#include "../firmware/Desk/format.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    char a[256],b[256];
    unsigned long samples[]={0,1,9,10,999,UINT_MAX,ULONG_MAX};
    for(unsigned i=0;i<sizeof samples/sizeof *samples;i++) {
        unsigned long v=samples[i];
        for(size_t cap=0;cap<sizeof a;cap++) {
            memset(a,0x55,sizeof a);memset(b,0x55,sizeof b);
            int x=snprintf(a,cap,"v=%lu hex=%08lX avg=%u.%03u %s signed=%ld %%\r\n",v,v,(unsigned)v,(unsigned)(v%1000),"invalid",LONG_MIN);
            int y=desk_format(b,cap,"v=%lu hex=%08lX avg=%u.%03u %s signed=%ld %%\r\n",v,v,(unsigned)v,(unsigned)(v%1000),"invalid",LONG_MIN);
            assert(x==y && memcmp(a,b,sizeof a)==0);
        }
    }
    for(int v=-10000;v<=10000;v++) {
        int x=snprintf(a,sizeof a,"%d %06d %u %02X",v,v,(unsigned)v,(unsigned)v);
        int y=desk_format(b,sizeof b,"%d %06d %u %02X",v,v,(unsigned)v,(unsigned)v);
        assert(x==y && strcmp(a,b)==0);
    }
    puts("integer protocol formatter: libc differential and truncation checks passed");
    return 0;
}
