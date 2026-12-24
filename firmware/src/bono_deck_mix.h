/* SPDX-License-Identifier: GPL-3.0-only */
/* One bounded mono phrase at half rate. Only the chosen layer writes it.
 * The audio core reads after joining the renderers. No feedback path. */
#define DECK_N 5408u
static int16_t deck_line[DECK_N] __attribute__((section(".pool")));

static int deck_gain(unsigned k,int level)
{
    return k<4 && deck.gain[k]?mulq16(level,(16-deck.gain[k])*4096u):level;
}
/* A variable low shelf on the kit. Dry and send levels share this signal.
 * Ramp between blocks, including the stereo side of a sliced break. */
static __attribute__((noinline)) void deck_lift(unsigned k,int32_t *b,int32_t *side,unsigned n)
{
    int goal=(deck.kit&(1u<<k))?clamp(-deck.floor-6,0,10)*25:0;
    int start=deck.lift[k],end=start+clamp(goal-start,-12,12);
    deck.lift[k]=end;
    for(unsigned j=0;j<=(side!=0);j++){
        int32_t *p=j?side:b;
        int32_t lo=deck.pole[k][j];
        if(start==end){
            for(unsigned i=0;i<n;i++){
                lo+=(p[i]-lo)>>4;
                p[i]-=(lo*end)>>8;
            }
        }else for(unsigned i=0;i<n;i++){
            lo+=(p[i]-lo)>>4;
            int w=start+(int)i*(end-start)/(int)CTL;
            p[i]-=(lo*w)>>8;
        }
        deck.pole[k][j]=end?lo:0;
    }
}
/* Sample only this part's stereo contribution after level, fades, pan and
 * rests. Reject the low end and round off the top before decimation. */
static __attribute__((noinline)) void deck_record(int32_t **bus,int32_t pre[][CTL],unsigned n)
{
    unsigned pos=(deck.echo-1)/2;
    int hp=deck.hp;
    for(unsigned i=0;i+1<n && pos<deck.len;i+=2,pos++){
        int x=0;
        for(unsigned j=0;j<2;j++)
            x+=bus[j][i]-pre[j][i]+bus[j][i+1]-pre[j][i+1];
        x>>=2;
        hp+=(x-hp)>>4;
        int edge=clamp((int)(deck.len-pos),0,128);
        if(pos<(unsigned)edge)edge=pos;
        deck_line[pos]=clamp(x-hp,-32767,32767)*edge>>7;
    }
    deck.hp=hp;
}
/* Replies alternate sides with progressively lower gain and bandwidth.
 * The clock runs even through rests. No delayed values survive a reset. */
static __attribute__((noinline)) void deck_reply(unsigned n)
{
    unsigned age=deck.echo-1;
    int dub=deck.throwing>0;
    unsigned count=dub?8:3;
    static const uint8_t weight[]={244,187,144,106,81,62,45,33};
    unsigned next=(deck.tap+1)*deck.interval;
    /* Nothing to sum between taps. Preserve the final sample that
     * releases the gesture, and the first half-rate sample of each tap. */
    if(age+n<=next && (!deck.tap || (deck.tap<count && age+deck.interval-next>=deck.len*2))){
        deck.echo+=n;
        return;
    }
    for(unsigned i=0;i<n;i++,age++){
        if(age>=next){deck.tap++;deck.tone=0;next+=deck.interval;}
        if(!deck.tap)continue;
        unsigned at=age+deck.interval-next;
        if(at>=deck.len*2){
            if(deck.tap==count){deck.echo=0;deck.throwing=0;return;}
            continue;
        }
        int s=deck_line[at/2];
        if(at&1)s=(s+(at/2+1<deck.len?deck_line[at/2+1]:0))>>1;
        deck.tone+=((s-deck.tone)*(150-13*deck.tap))>>8;
        int y=(deck.tone*weight[deck.tap-1]*9)>>10;
        mix_l[i]+=deck.tap&1?y:y/2;
        mix_r[i]+=deck.tap&1?y/2:y;
    }
    deck.echo=age+1;
}
