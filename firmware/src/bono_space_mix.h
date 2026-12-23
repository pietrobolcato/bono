/* SPDX-License-Identifier: GPL-3.0-only */
/* Temporary mix moves. The transport sets up each block before the two
 * cores split the tracks. Meter and filter history belong to the track,
 * scratch belongs to the rendering core. No patch or voice is modified. */
enum { SPACE_KIT=1, SPACE_LOW, SPACE_CHORD, SPACE_REST, SPACE_HOOK, SPACE_SUB };
static struct {
    uint32_t goal,energy[4],edge[4];
    uint8_t mode,mask,last,previous,meter,cancel;
    int wet,next,alpha;
    int32_t low[4][5][2];
} space;
static int32_t space_before[2][5][CTL] __attribute__((section(".pool")));

/* Measure the increment, never the accumulated bus. Both the stereo
 * paths and the three sends follow the move. Existing returns ring out. */
static __attribute__((noinline)) void space_bus(unsigned k,unsigned n,int after)
{
    if(k>=4 || !(space.meter || (space.mask&(1u<<k))))return;
    unsigned c=MC_CPU()&1u;
    int32_t *bus[]={c?c1_mix.l:mix_l,c?c1_mix.r:mix_r,c?c1_mix.c:send_c,
                    c?c1_mix.d:send_d,c?c1_mix.rv:send_r};
    int32_t (*pre)[CTL]=space_before[c];
    if(!after){
        for(unsigned j=0;j<(space.meter?2:5);j++)memcpy(pre[j],bus[j],n*sizeof(int32_t));
        return;
    }
    if(space.meter){
        unsigned level=0,edge=0;
        for(unsigned i=0;i+1<n;i+=8){
            int x=bus[0][i]-pre[0][i]+bus[1][i]-pre[1][i];
            int y=bus[0][i+1]-pre[0][i+1]+bus[1][i+1]-pre[1][i+1];
            level+=x<0?-x:x;
            edge+=y<x?x-y:y-x;
        }
        space.energy[k]+=level;space.edge[k]+=edge;
        return;
    }
    for(unsigned j=0;j<5;j++){
        int32_t *z=space.low[k][j],*out=bus[j];
        int wet=space.wet,step=space.next-wet;
        for(unsigned i=0;i<n;i++){
            int dry=out[i]-pre[j][i],delta=-dry;
            if(space.mode<=SPACE_CHORD){
                /* Six fractional bits keep the slow high pass free of DC bias. */
                z[0]+=(int32_t)((((int64_t)dry*64-z[0])*space.alpha+16384)>>15);
                if(space.mode==SPACE_LOW)delta=-(z[0]>>6);
                else{
                    z[1]+=(int32_t)(((int64_t)(z[0]-z[1])*space.alpha+16384)>>15);
                    delta+=z[1]>>6;
                }
            }
            out[i]+=(int32_t)(((int64_t)delta*(wet+(step*(int)i>>CTL_LOG2)))>>15);
        }
    }
}
