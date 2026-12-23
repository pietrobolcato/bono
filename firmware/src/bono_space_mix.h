/* SPDX-License-Identifier: GPL-3.0-only */
/* Temporary mix moves. The transport sets up each block before the two
 * cores split the tracks. Meter and filter history belong to the track,
 * scratch belongs to the rendering core. No patch or voice is modified. */
enum { SPACE_KIT=1, SPACE_LOW, SPACE_CHORD, SPACE_REST, SPACE_HOOK, SPACE_SUB };
static struct {
    uint32_t goal,energy[4],edge[4];
    uint8_t mode,mask,last,previous,meter,cancel,routed;
    int wet,next,alpha;
    int32_t low[4][5][2];
} space;
static int32_t space_before[2][5][CTL] __attribute__((section(".pool")));

/* Keep the sample loop small on both cores. A quiet send or silent
 * part needs no filtering once its history is empty. */
static __attribute__((noinline)) void space_channel(int32_t *z,int32_t *out,
                                                    const int32_t *pre,unsigned n)
{
    int32_t a=z[0],b=z[1];
    if(!(a|b) && !memcmp(out,pre,n*sizeof *out))return;
    int mode=space.mode,alpha=space.alpha,wet=space.wet;
    int step=space.next-wet;
    if(mode>SPACE_CHORD && wet==32768 && !step){
        memcpy(out,pre,n*sizeof *out);
        return;
    }
    int gain=wet*CTL;
    for(unsigned i=0;i<n;i++,gain+=step){
        int dry=out[i]-pre[i],delta=-dry;
        if(mode<=SPACE_CHORD){
            /* Six fractional bits keep the slow high pass free of DC bias. */
            a+=(int32_t)(((int64_t)(dry*64-a)*alpha+16384)>>15);
            if(mode==SPACE_LOW)delta=-(a>>6);
            else{
                b+=(int32_t)(((int64_t)(a-b)*alpha+16384)>>15);
                delta+=b>>6;
            }
        }
        out[i]+=(int32_t)(((int64_t)delta*(gain>>CTL_LOG2))>>15);
    }
    z[0]=a;z[1]=b;
}

/* Measure the increment, never the accumulated bus. Both the stereo
 * paths and the three sends follow the move. Existing returns ring out. */
static __attribute__((noinline)) void space_bus(unsigned k,unsigned n,int after)
{
    if(!space.routed)return;
    int capture=deck.echo && deck.echo<=2*deck.len && deck.capture==k+1;
    if(k>=4 || !(capture || space.meter || (space.mask&(1u<<k))))return;
    unsigned c=MC_CPU()&1u;
    int32_t *bus[]={c?c1_mix.l:mix_l,c?c1_mix.r:mix_r,c?c1_mix.c:send_c,
                    c?c1_mix.d:send_d,c?c1_mix.rv:send_r};
    int32_t (*pre)[CTL]=space_before[c];
    if(!after){
        for(unsigned j=0;j<((space.mask&(1u<<k))?5:2);j++)memcpy(pre[j],bus[j],n*sizeof(int32_t));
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
    }else if(space.mask&(1u<<k)){
        for(unsigned j=0;j<5;j++)space_channel(space.low[k][j],bus[j],pre[j],n);
    }
    if(capture)deck_record(bus,pre,n);
}

static __attribute__((noinline)) void deck_prepare(unsigned n)
{
    space.routed=1;
    /* Clear just this block in case the captured track rests or is shed. */
    unsigned pos=(deck.echo-1)/2;
    memset(deck_line+pos,0,clamp(deck.len-pos,0,n/2)*sizeof *deck_line);
}
