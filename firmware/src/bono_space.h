/* SPDX-License-Identifier: GPL-3.0-only */
/* Listen for a bar, then use the next Flow decision as a downbeat.
 * This is a reader of the route, never a source of extra decisions. */
static int space_enabled(void)
{
    return amb_walk_value(0)==WALK_BARS && flow_change()==3 && bono_scope()==BONO_BOTH &&
           !(amb_controls.walk[5]&8) && !recall_bar && !amb_pending_ready && !ambr.loading &&
           !travel.ready && ambr.solo<0 && flow.explore!=FLOW_AIM && !flow.pick && flow.pending!=2;
}
static unsigned space_eligible(void)
{
    unsigned mask=flow_protected();
    for(unsigned k=0;k<4;k++)
        if(!bono_source(k) || bono_source(k)==BONO_GRID || bono_section(k) ||
           ambr.handoff[k] || bono_follows(k))mask|=1u<<k;
    return 15u&~mask;
}
static __attribute__((noinline)) void space_choose(void)
{
    unsigned eligible=space_eligible(),total=1;
    unsigned part[4]={0},level[4]={0},bright[4]={0},share[4];
    /* Include protected parts in the denominator, but never target them. */
    unsigned samples=(FS*240u/8)/amb.global[G_BPM];
    for(unsigned k=0;k<4;k++){
        unsigned p=bono_part(k),v=space.energy[k]/samples;
        total+=v;
        if((eligible&(1u<<k)) && v>level[p]){
            level[p]=v;part[p]=1u<<k;
            bright[p]=space.edge[k]>space.energy[k]/20;
        }
    }
    for(unsigned p=0;p<4;p++)share[p]=level[p]*100/total;
    flow_point_t a=flow.now,b=flow_forecast(1);
    int lift=b.y-a.y>=4 && b.y>=2;
    int leave=b.phase==FLOW_SPACE && a.phase!=FLOW_SPACE;
    int peak=b.phase==FLOW_PEAK && a.phase!=FLOW_PEAK;
    int change=a.kit!=b.kit,call=a.hook!=b.hook || b.phase==FLOW_RETURN;
    unsigned kit=share[0],sub=share[1],hook=share[2],bed=share[3];
    int score=7;
    for(unsigned i=SPACE_KIT;i<=SPACE_SUB;i++){
        if(space.last==i || space.previous==i)continue;
        unsigned p=(i==SPACE_LOW || i==SPACE_SUB)?1:(i==SPACE_CHORD || i==SPACE_HOOK)?2:0;
        if(share[p]<6 || level[p]<20)continue;
        if(i>=SPACE_REST && (share[p]>54 || share[p]<11))continue;
        int w=0;
        switch(i){
        case SPACE_KIT:if((leave||change) && bright[0] && kit>=14)w=leave?9:6;break;
        case SPACE_LOW:if((peak||lift) && kit>=12 && sub>=12 && hook+bed>=15 && hook<60)w=peak?9:6;break;
        case SPACE_CHORD:if(call && bright[2] && hook>=18 && kit>=12)w=7;break;
        case SPACE_REST:if(leave && hook+bed>=31 && kit>=16)w=9;break;
        case SPACE_HOOK:if(call && change && kit>=18 && bed>=8 && hook>=16)w=8;break;
        case SPACE_SUB:if((peak||lift) && a.sub!=b.sub && level[1]>=400 && kit>=15 && sub>=13)w=7;break;
        }
        if(!w)continue;
        w+=amb_hash(amb.policy.seed+flow.serial*193u+i*331u)%5u;
        if(space.last && ((i<=SPACE_CHORD)==(space.last<=SPACE_CHORD)))w-=2;
        if(w>score){
            score=w;space.mode=i;
            space.mask=part[p]|(i==SPACE_LOW?part[0]:0);
        }
    }
    if(space.mode){
        space.cancel=0;
        space.previous=space.last;space.last=space.mode;
        space.goal=bono_time.bar+2;
        memset(space.low,0,sizeof space.low);
    }
}
static void space_boundary(void)
{
    unsigned bar=bono_time.bar;
    if(space.mode && flow.pending==2)space.cancel=1;
    int ready=auto_walk.armed && flow.serial>=14 && space_enabled() &&
              (!space.last || bar+3-space.goal>=96);
    if(space.meter && ready && !flow.pending && flow.serial>=15 && (auto_walk.due>>4)==bar+1)
        space_choose();
    space.meter=ready && !space.mode && (auto_walk.due>>4)==bar+2;
    if(space.meter){
        memset(space.energy,0,sizeof space.energy);memset(space.edge,0,sizeof space.edge);
    }
}
/* Cubic ease, Q15. Express times in thousandths of a bar relative to the
 * downbeat, so moving the tempo does not leave a voice behind. */
static int space_ease(int x)
{
    x=clamp(x,0,32768);
    return ((x*x>>15)*(98304-2*x))>>15;
}
static __attribute__((noinline)) void space_shape(unsigned fraction)
{
    static const int16_t times[][4]={
        {-1850,-340,-140,120},{-1650,-320,-130,18},{-1960,-980,-720,680},
        {-1020,-980,-40,-2},{-2100,-1980,-130,-10},{-545,-495,940,997}
    };
    int bar=(int)(bono_time.bar-space.goal);
    const int16_t *w=times[space.mode-1];
    int t=bar*8000+(int)(fraction*8000>>16);
    /* Once the intended automatic stop is queued the clock already points
     * to the following one. Only an actual re-arm should cancel the ride. */
    space.wet=space.next;
    if(!space_enabled() || (space.mask&space_eligible())!=space.mask ||
       (bar==-2 && !flow.pending && (!auto_walk.armed || (auto_walk.due>>4)!=space.goal-1)))
        space.cancel=1; /* latch cancellation, release gently over about 23 ms */
    if(space.cancel)space.next=space.wet>1024?space.wet-1024:0;
    else{
        int u=t<8*w[1]?(t-8*w[0])*4096/(w[1]-w[0]):(8*w[3]-t)*4096/(w[3]-w[2]);
        int g=space_ease(u);
        space.next=g;
        if(space.mode==SPACE_LOW){
            space.alpha=33+((g*g>>15)*754>>15);
            space.next=g*28836>>15;
        }else if(space.mode<=SPACE_CHORD){
            /* 0.84 * 0.029^g, sampled at sixteenths, Q15 */
            static const uint16_t lp[]={27525,22061,17682,14172,11359,9104,7297,5848,4687,
                                         3757,3011,2413,1934,1550,1243,996,798};
            int j=g*16>>15;
            space.alpha=j==16?lp[16]:lp[j]+((lp[j+1]-lp[j])*(g&2047)>>11);
            space.next=space_ease(g*12/5);
        }
    }
    if(!space.next && !space.wet && (t>=8*w[3] || space.cancel))space.mode=space.mask=0;
}
