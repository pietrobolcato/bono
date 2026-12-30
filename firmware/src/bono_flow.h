/* SPDX-License-Identifier: GPL-3.0-only
 * Flow plans in musical phrases. Scores still own every microtimed attack,
 * note-off and automation event. Only change a source at a downbeat. */
enum { FLOW_AIM=1, FLOW_LIVE };
enum { FLOW_FIRST_SPAN=13 };
enum { FLOW_TAKE,FLOW_RISE,FLOW_PEAK,FLOW_SPACE,FLOW_LAND,FLOW_RETURN };
enum { FLOW_ECHO,FLOW_FILTER,FLOW_SWAP,FLOW_DIP,FLOW_CUT };
#include "bono_port_route.h"
typedef struct {
    port_site_t film; /* Runtime only. Follows a phrase through trail and album. */
    int8_t x,y;
    uint8_t kit,sub,hook,bed,phase,fx,voice,window,span,age,colour,seat,role,sound;
} flow_point_t;
static struct {
    flow_point_t now,trail[8],aim,queued,album[4];
    uint16_t visit[4];
    uint32_t serial;
    int16_t send[4],filter[4],trim[4];
    int8_t pick;
    volatile uint8_t pending;
    uint8_t count,explore,from_flow,glide,stage,blocked,cool[4],incoming[4],opening,echo,age,automatic;
} flow;
static int flow_page(void){return ambr.view==2 && ambr.page==6;}
/* Save the new preference outside the four old style IDs. Leave the
 * old clock, scope, sound-lock and grid fields in their original positions. */
static unsigned flow_memory(void){unsigned v=amb_controls.walk[4];return v<4?14:v-4;}
static unsigned flow_change(void){unsigned v=amb_walk_value(3);return v<=1?0:v<=2?1:v<=4?2:3;}
static int flow_set(void){return flow.serial>FLOW_FIRST_SPAN+2 && flow_change()==3;}
static unsigned flow_pace(void)
{
    if(amb_walk_unit()==WALK_BARS)for(unsigned n=0;n<4;n++)
        if(amb_walk_value(1)==(16u>>n) && amb_walk_value(2)==(32u>>n))return n;
    return 4;
}
static void flow_pace_set(unsigned n)
{
    amb_walk_clock(WALK_BARS,!!amb_walk_value(0));
    amb_controls.walk[1]=16u>>n;amb_controls.walk[2]=32u>>n;
    amb_auto_reset();
}
/* One bar into the bass handoff, one more into the answering part.
 * The display follows the existing stages. It never advances the transport. */
static int flow_moving(void){return flow.glide && flow.stage && song.playing && flow.age<2;}
#include "bono_reprise.h"
static void flow_cancel(void){flow.pick=flow.explore=0;}
static void flow_stop(void)
{
    voices.fade=voices.rise=0;
    flow.stage=flow.pending=0;
    flow_cancel();
}
static void flow_manual(void)
{
    voices.own=voices.away=voices.left=voices.rest=voices.loop=0;
    flow_stop();flow.opening=0;amb_auto_reset();
    if(!travel.ready && flow.serial){
        memset(bono_mix.colour,0,sizeof bono_mix.colour);
        bono_end_visit();
    }
}
static void flow_edit(unsigned k)
{
    if(!flow.automatic){refrain_cancel(k);flow.cool[k]=4;flow.blocked|=1u<<k;}
}
static unsigned flow_opening(void);
static void flow_reset(void)
{
    memset(&voices,0,sizeof voices);
    memset(&flow,0,sizeof flow);
    memset(&space,0,sizeof space);
    flow.now.span=FLOW_FIRST_SPAN;
    flow.now.film=(port_site_t){.key=amb.policy.seed,.cam=1};
    port_cut(flow.now.film);
    flow.opening=flow_opening();
    flow.echo=4;
    for(unsigned k=0;k<4;k++){
        unsigned g=amb_controls.groove[k];
        if(g && g<BONO_GRID){
            unsigned bank=(g-1)/4;
            switch((g-1)%4){
            case 0:flow.now.kit=bank;break;
            case 1:flow.now.sub=bank;break;
            case 2:flow.now.hook=bank;break;
            case 3:flow.now.bed=bank;break;
            }
        }
    }
    static const int8_t weight[]={7,-5,2,-8,0,-2,-3,6};
    _Static_assert(NELEM(weight)==NELEM(bono_keys),"A Compass position for each kit");
    flow.now.x=weight[flow.now.kit];
    auto_walk.serial=0;
}
static unsigned flow_family(int x,unsigned d)
{
    /* Slices, broken grooves, heartbeat, toms, half-time and dub. */
    return x<=-6?3:x<=-3?1:x<0?5:x<3?4:x<6?2:(d&1?0:5);
}
static void flow_aim(flow_point_t *p)
{
    p->kit=p->sub=flow_family(p->x,1);
    p->phase=p->y<=-3?FLOW_SPACE:p->y>=4?FLOW_PEAK:FLOW_LAND;
    p->fx=p->y<=-3?FLOW_ECHO:FLOW_SWAP;
    p->window=p->y>=4?2:p->y<=-3?1:0;
}
/* Forecast on a private copy. Each stop describes a pulse pair, an
 * answering motif with its echo character, and a sound visit. */
static flow_point_t flow_forecast(int ahead)
{
    if(ahead<=0)return ahead?flow.trail[-ahead-1]:flow.now;
    flow_point_t p=flow.now,hist[8];
    memcpy(hist,flow.trail,sizeof hist);
    unsigned count=flow.count,since=flow.echo,depth=flow_change();
    for(int i=1;i<=ahead;i++){
        unsigned d=amb_hash(amb.policy.seed+(flow.serial+i)*19333u);
        flow_point_t old=p;
        if(++p.age>=p.span){p.age=0;p.span=12+(d>>8)%7;}
        p.seat=0;
        int set=depth==3 && flow.serial+i>FLOW_FIRST_SPAN+2;
        if(depth==3 && !p.age)p.colour=(p.colour+1+(d&1))%3;
        unsigned left=p.span-p.age;
        /* Accelerate in stages. Leave a whole phrase after the crest
         * to hear the feedback die, then land on a fresh rhythmic pair. */
        int y=left<=2?-6:left<=4?-3:left<=7?7:p.age<3?(int)p.age-2:3;
        int radius=depth==3?8:2+depth;
        p.y=clamp(y+(int)((d>>14)%3)-1,-radius,radius);
        p.phase=y< -2?FLOW_SPACE:y>4?FLOW_PEAK:y<0?FLOW_LAND:FLOW_RISE;
        if(!p.age || p.age==3 || left==7 || left==3){
            int x=(int)((d>>20)%17)-8;
            if(x*p.x>0 && (d&2))x=-x;
            p.x=clamp(x,-radius,radius);
            p.kit=flow_family(p.x,d);
            p.sub=(d&4)?p.kit:old.kit;
        }
        if((d&8) || !p.age)p.hook=(d>>10)%6;
        if(!p.age || left==4)p.bed=(d>>6)%6;
        p.window=p.phase==FLOW_SPACE?1:p.phase==FLOW_PEAK?2:0;
        p.fx=p.phase==FLOW_SPACE?FLOW_ECHO:p.kit!=old.kit?((!p.age && (d&7)==0)?FLOW_CUT:FLOW_SWAP):
             p.phase==FLOW_PEAK?FLOW_FILTER:(d&1?FLOW_DIP:FLOW_ECHO);
        if((p.age&1)==0)p.voice=1+(d>>18)%9;
        p.film=port_next(i==1?port_run.site:old.film,d,p.y);
        if(++since>=4 && count>=3 && p.age && left>2 && (!set || (p.age>=4 && p.age!=5)) && (d>>5)%60<flow_memory()){
            unsigned a=p.age,b=p.span;
            p=hist[2+(d>>17)%(count-2)];
            /* A long return borrows one recorded hook over the current
             * rhythm section. Use completed groups so peeking is read-only. */
            if(set){
                unsigned serial=flow.serial+i-1;
                flow_point_t *h=&flow.album[((serial>>3)-2-((d>>15)&1))&3];
                p.seat=0;
                if(h->seat && (a==4 || a>=9) && (a==4 || (d&3))){
                    p=old;p.film=h->film;p.hook=h->hook;p.fx=h->fx;p.window=h->window;
                    p.seat=h->seat;p.role=h->role;p.sound=h->sound;
                }
                p.colour=old.colour;
            }
            p.phase=FLOW_RETURN;p.age=a;p.span=b;since=0;
        }
        for(unsigned j=7;j;j--)hist[j]=hist[j-1];
        hist[0]=old;
        if(count<8)count++;
    }
    return p;
}
static void flow_scroll(int delta)
{
    if(flow.pending==2)return;
    if(flow.pending==1)flow.pending=0;
    flow.explore=0;flow.pick=clamp(flow.pick+delta,-(int)(flow.count<4?flow.count:4),4);
}
static unsigned flow_protected(void)
{
    unsigned mask=amb_travel_guard()|ensemble_stop_mask|refrain_hold();
    for(unsigned k=0;k<4;k++){
        const amb_layer_t *l=amb.layer+k;
        if(l->base[P_MUTE] || !l->level || !l->generated || l->role==6 || acid_active(k) ||
           l->mode==AMB_ARP || l->mode==AMB_CHANT || flow.cool[k] ||
           (amb_controls.groove[k] && !amb_controls.motion[k]) ||
           ((amb_controls.walk[5]&4) && amb_controls.groove[k]==BONO_GRID))mask|=1u<<k;
    }
    return mask;
}
static void flow_step(flow_point_t next)
{
    /* Keep an audible phrase and the specific instrument that played it.
     * Never store an offered voice, a muted layer or another reprise. */
    if(flow_change()==3 && flow.now.phase!=FLOW_RETURN && flow.now.phase!=FLOW_SPACE){
        unsigned guard=flow_protected();
        for(unsigned k=0;k<4;k++){
            unsigned g=amb_controls.groove[k];
            if((guard&(1u<<k)) || bono_mix.guest==k+1 || !g || g>=BONO_GRID ||
               (g-1)%4!=2 || ambr.handoff[k] || amb_acid(&amb.layer[k]))continue;
            flow_point_t *h=&flow.album[(flow.serial>>3)&3];
            *h=flow.now;h->hook=(g-1)/4;h->seat=k+1;
            h->role=amb.layer[k].role;h->sound=amb.layer[k].patch+1;
            break;
        }
    }
    for(unsigned j=7;j;j--)flow.trail[j]=flow.trail[j-1];
    flow.trail[0]=flow.now;
    if(flow.count<8)flow.count++;
    flow.serial++;
    flow.echo=next.phase==FLOW_RETURN?0:clamp(flow.echo+1,0,9);
    flow.glide=flow.pending==2 && flow.explore==FLOW_LIVE;
    flow.now=next;port_cut(next.film);
    flow.stage=1;flow.blocked=flow_protected();flow.age=0;
    for(unsigned k=0;k<4;k++)if(flow.cool[k])flow.cool[k]--;
    ambr.dirty=1;
}
/* A chapter takes 12 to 18 moves. Each family gets its own downbeat.
 * The studio kit and bass are often adjacent in the panel, so a rotating
 * start slot sampled every eighth move used to starve one of them. */
static void flow_orchestrate(const flow_point_t *p,unsigned scope)
{
    unsigned age=p->age;
    if(scope==BONO_BOTH && (bono_mix.guest?age<=2:age==6 && p->phase!=FLOW_RETURN)){
        role_pending=flow.blocked|(voices.away && refrain_enabled()?voices.away:0);role_serial++;amb_change_role();role_pending=0;
        return;
    }
    unsigned want=age==3?0:age==5?1:p->phase==FLOW_RETURN?2:age==2?3:
                  age==1 || age==4 || age==7 || age==10?2:4;
    if(want==4)return;
    for(unsigned j=0;j<4;j++){
        unsigned k=(flow.serial+j)&3;
        if((flow.blocked&(1u<<k)) || bono_mix.guest==k+1 || ambr.handoff[k] ||
           ambr.fade_slot[k] || bono_part(k)!=want || amb_acid(&amb.layer[k]))continue;
        unsigned patch=amb.layer[k].patch;
        if(p->phase==FLOW_RETURN && p->seat){
            if(k+1!=p->seat || p->role!=amb.layer[k].role)continue;
            bono_mix_sound(k,4,p->sound);
        }else{
            bono_mix_sound(k,4*(1+flow.visit[k]++),0);
            if(amb.layer[k].patch==patch)bono_mix_sound(k,4*(1+flow.visit[k]++),0);
        }
        break;
    }
}
/* Acid follows the chapter without replacing its source or taking part
 * in sound lotteries. Return plays the player's own phrase again. */
static void acid_chapter(unsigned k,const flow_point_t *p,unsigned depth)
{
    acid_line_t base=acid_read(&amb_controls,k),line=base;
    if(p->phase==FLOW_SPACE){
        line.density=(base.density+1)/2;
        line.accent=base.accent/2;line.slide=base.slide/2;
    }else if(p->phase!=FLOW_RETURN && p->phase!=FLOW_LAND){
        unsigned lead=amb.layer[k].role==7,seed=lead?p->hook:p->sub;
        if(depth>1 && (lead || p->phase==FLOW_PEAK))
            line.phrase=1+(base.phrase+seed%6)%7;
        if(p->phase==FLOW_PEAK){
            line.density=clamp(base.density+depth+1,1,16);
            line.slide=clamp(base.slide+depth*15,0,100);
        }
        if(p->phase==FLOW_RISE || p->phase==FLOW_PEAK)
            line.accent=clamp(base.accent+depth*12,0,100);
    }
    acid_part[k].live=line;
}
static void flow_apply(int stopped)
{
    if(!flow.stage)return;
    unsigned stage=flow.stage;
    const flow_point_t *p=&flow.now;
    unsigned depth=flow_change(),scope=bono_scope();
    flow.blocked|=flow_protected();
    /* A new groove is the starting point for the next manual turn. */
    if(stage==1){
        memset(flow.incoming,0,sizeof flow.incoming);
        travel.ready=0;travel.wanted=bono_mix.position=0;bono_mix.edited=0;
        if(scope!=BONO_SOUNDS && depth>=2 && !ambr.generate_queued){
            for(unsigned k=0;k<4;k++)if(!(flow.blocked&(1u<<k)) && !amb_controls.groove[k]){
                unsigned f=p->age&1;
                if(amb.policy.pending[f]==255)amb_policy_choose(&amb.policy,f,
                    (f?p->hook:p->kit)%amb_style_count(f),0);
                break;
            }
        }
    }
    for(unsigned k=0;k<4;k++){
        if(acid_active(k)){
            if(stage==1 && depth && scope!=BONO_SOUNDS && amb_walk_value(0) &&
               !acid_part[k].next.phrase && !flow.cool[k] &&
               !((amb_travel_guard()|ensemble_stop_mask)&(1u<<k)))
                acid_chapter(k,p,depth);
            continue;
        }
        if(flow.blocked&(1u<<k))continue;
        unsigned g=amb_controls.groove[k],part=bono_part(k);
        if(g && depth>=2 && scope!=BONO_SOUNDS && !(amb_controls.section[k]&3)){
            if(g==BONO_GRID){
                if(stage==1)amb_controls.groove_shift[k]=p->phase==FLOW_SPACE?-1:
                    p->phase==FLOW_PEAK?16*(1+p->kit%3):p->kit%4;
            }else if(stopped || p->fx==FLOW_CUT || stage==(part==1?2u:part==2?(amb_walk_value(1)<=2?2u:3u):1u)){
                unsigned bank=part==0?p->kit:part==1?p->sub:part==2?p->hook:p->bed;
                if(!part && bank!=(g-1)/4 && !stopped)flow.incoming[k]=g;
                amb_controls.groove[k]=1+bank*4+part;
                amb_controls.groove_shift[k]=0;
            }
        }
    }
    /* The opening arc and the start of the next phrase keep the
     * original Flow handoffs. The new kit enters once that phrase lands. */
    int set=flow_set();
    /* Change only one voice per offer. Never ask for a second crossfade
     * while the preceding one is using the shared tail. */
    if(stage==1 && depth && scope!=BONO_GROOVE && !amb_tail_any() && !voices.fade && !voices.rise &&
       flow.trail[0].phase!=FLOW_SPACE &&
       p->phase!=FLOW_SPACE && (set || p->phase==FLOW_RETURN || !(flow.serial%(depth==1?6:2)))){
        flow.automatic=1;
        if(set)flow_orchestrate(p,scope);
        else if(scope==BONO_BOTH && depth>=2 && (bono_mix.guest || flow.serial%10==0)){
            role_pending=flow.blocked|(voices.away && refrain_enabled()?voices.away:0);role_serial++;amb_change_role();role_pending=0;
        }else for(unsigned j=0;j<4;j++){
            unsigned k=(j+flow.serial/2+1)&3;
            if((flow.blocked&(1u<<k)) || bono_mix.guest==k+1 || ambr.handoff[k] || ambr.fade_slot[k])continue;
            unsigned part=bono_part(k);
            if(part<2 && (depth<3 || (flow.serial&7)))continue;
            if(p->phase==FLOW_RETURN && part!=2)continue;
            bono_mix_sound(k,4*p->voice,0);
            break;
        }
        flow.automatic=0;
    }
    flow.stage=stopped || stage>=3 || p->fx==FLOW_CUT?0:stage+1;
}
static void flow_jump(void)
{
    if((flow.explore!=FLOW_AIM && !flow.pick) || flow.pending==2)return;
    flow.queued=flow.explore?flow.aim:flow_forecast(flow.pick);
    if(flow.explore){
        flow_aim(&flow.queued);
        flow.queued.film=port_next(port_run.site,amb_hash(amb.policy.seed+flow.serial),flow.queued.y);
    }
    if(flow.explore)flow.explore=FLOW_LIVE;
    flow.pick=0;
    /* Until the downbeat, cancelling Explore must preserve the scored
     * opening and any existing automatic deadline. */
    if(song.playing){RING_PUBLISH();flow.pending=2;}
    else{flow.opening=0;amb_auto_reset();flow_step(flow.queued);flow_apply(1);}
}
static void flow_boundary(void)
{
    if(ambr.loading)return;
    refrain_bar();
    if(flow.age<255)flow.age++;
    if(flow.pending && (flow.pending==2 || amb_walk_value(0))){
        if(flow.pending==2){flow.opening=0;amb_auto_reset();}
        flow_step(flow.queued);flow.pending=0;
    }
    flow_apply(0);
}
static void amb_auto_tick(void)
{
    unsigned unit=amb_walk_value(0);
    if(!song.playing || !unit || recall_bar || ambr.loading){
        if(!song.playing)flow.pending=0;
        amb_auto_reset();return;
    }
    if(amb_pending_ready || flow.pending || flow.pick || flow.explore==FLOW_AIM || ambr.solo>=0 || (travel.ready && bono_mix.position!=travel.wanted))return;
    unsigned now=unit==WALK_BARS?ambr.step:fm1_ms;
    if(flow.opening){
        if(ambr.step/16+1<flow.opening)return;
        flow.opening=0;auto_walk.armed=1;auto_walk.due=now;
    }
    if(auto_walk.armed && (int32_t)(now-auto_walk.due)<0)return;
    if(flow.stage && amb_walk_value(1)>2)return;
    if(auto_walk.armed){
        flow.queued=flow_forecast(1);
#ifdef SYM_DEVICE
        sy_guide_t guide={.word=sy_direction};
        flow_point_t *q=&flow.queued;
        if(guide.weight && q->phase!=FLOW_RETURN && flow_change()>=2){
            int w=guide.weight;
            q->y=clamp(q->y+(guide.y-q->y)*w/8,-8,8);
            q->x=clamp(q->x+(guide.x-q->x)*w/8,-8,8);
            if(!q->age || q->age==3 || w>=6){
                q->kit=flow_family(q->x,flow.serial);
                q->sub=q->kit;
            }
            q->window=q->y<=-3?1:q->y>=4?2:0;
            q->phase=q->window==1?FLOW_SPACE:q->window==2?FLOW_PEAK:FLOW_LAND;
            q->fx=q->window==1?FLOW_ECHO:FLOW_SWAP;
            duet.changed++;
        }
#endif
        RING_PUBLISH();flow.pending=1;
    }
    unsigned lo=amb_walk_value(1),hi=amb_walk_value(2);
    unsigned wait=lo+amb_hash(amb.policy.seed+ ++auto_walk.serial*65537u)%(hi<lo?1:hi-lo+1);
    /* Stay on phrase boundaries at the four musical speeds. Respect
     * independently chosen limits exactly, including single-bar grids. */
    if(flow_pace()<4){
        unsigned size=lo>=8?4:2;
        wait=lo+(wait-lo)/size*size;
        unsigned rem=(now/16+wait+1)%size;
        if(rem)wait=wait+size-rem<=hi?wait+size-rem:wait-rem;
    }
    auto_walk.due=unit==WALK_BARS?(now/16+wait)*16:now+wait*amb_clock_interval(unit);
    auto_walk.armed=1;
}
/* Slew offsets in control time. Never change a saved send, LFO or fader. */
static __attribute__((noinline)) void flow_mix(unsigned k,track_t *t)
{
    int y=flow.now.y,fx=flow.now.fx,part=bono_part(k);
    int live=!travel.ready && !(flow.blocked&(1u<<k)) && !(amb_travel_guard()&(1u<<k)) && !ambr.loading;
    int air=live && part>=2 && !(amb_controls.walk[5]&8) && bono_scope()!=BONO_GROOVE;
    int send=air?(fx==FLOW_ECHO && flow.age<3?38:y<0?18:0):0;
    int tone=air?(y*3+(fx==FLOW_FILTER?9:0)):0;
    /* Move from hazy repeats through a close, dry passage into a more
     * open and animated one. Off returns to the player’s own sends. */
    int set=flow_set();
    if(air && set){
        int c=flow.now.colour;
        send+=!c?12:c==1?-26:0;
        tone+=!c?-5:c==1?12:6;
    }
    int drop=live && bono_scope()!=BONO_SOUNDS && y<0?
        (-y)*(part==0?3:part==1?1:part==2?2:0):0;
    /* Let the drums announce the new phrase before a lead answers. */
    if(live && bono_scope()!=BONO_SOUNDS && part>=2 && !flow.age && flow.trail[0].phase==FLOW_SPACE)drop+=32;
    if(live && fx==FLOW_DIP && !flow.age && part==1 && bono_scope()!=BONO_SOUNDS)drop+=18;
    /* One bar down and one bar up. Keep the bass and lone parts present. */
    if((voices.fade|voices.rise)&(1u<<k)){
        unsigned f=ride_phase>>8;
        if(voices.rise)f=255-f;
        int depth=28;
        if(part!=1)for(unsigned j=0;j<4;j++)
            if(j!=k && amb.layer[j].level && !amb.layer[j].base[P_MUTE]){depth=115;break;}
        drop=(int)(f*depth>>8);
    }
    int16_t *v=flow.send+k;
    *v+=clamp(send*32-*v,-2,2);
    flow.filter[k]+=clamp(tone*32-flow.filter[k],-2,2);
    flow.trim[k]+=clamp(drop*32-flow.trim[k],-2,2);
    t->p[P_LEVEL]=t->p[P_LEVEL]*(128-flow.trim[k]/32)/128;
    if(part>=2){
        t->p[P_DLY]=clamp(t->p[P_DLY]+*v/32,0,127);
        t->p[P_REV]=clamp(t->p[P_REV]+*v/64,0,127);
        if(set){
            t->p[P_REL]=clamp(t->p[P_REL]+*v/64,0,127);
            t->p[P_LD_FLT]=clamp(t->p[P_LD_FLT]+flow.filter[k]/64,-63,63);
        }
        t->p[P_FCUT]=clamp(t->p[P_FCUT]+flow.filter[k]/32,0,127);
        if(!amb.layer[k].engine)t->p[P_E4]=clamp(t->p[P_E4]+flow.filter[k]/32,0,127);
    }
}
static void flow_knob(unsigned k,int delta)
{
    uint8_t *cfg=amb_controls.walk;
    if(ambr.page==7 && timing_tab){
        if(!k)amb.release_ms=clamp(amb.release_ms+250*delta,250,AMB_MAX_TAIL_MS);
        else {
            unsigned flag=k==1?1:k==2?4:8;
            if((k==1)==(delta>0))cfg[5]|=flag;
            else cfg[5]&=~flag;
        }
    }else if(ambr.page==7 && k!=3)amb_walk_adjust(k,delta);
    else if(ambr.page==6 && flow.explore){
        if(k>1 || flow.pending==2 || flow_moving() || !delta)return;
        if(flow.explore==FLOW_LIVE)flow.aim=flow.now;
        int x=flow.aim.x,y=flow.aim.y;
        if(k==0)flow.aim.x=clamp(flow.aim.x+delta,-8,8);
        if(k==1)flow.aim.y=clamp(flow.aim.y+delta,-8,8);
        if(flow.aim.x!=x || flow.aim.y!=y){
            if(flow.pending==1)flow.pending=0;
            flow.explore=flow.aim.x==flow.now.x && flow.aim.y==flow.now.y?FLOW_LIVE:FLOW_AIM;
        }
    }else if(ambr.page==7 || k==1)cfg[3]=1u<<clamp((int)flow_change()+delta,0,3);
    else if(!k)flow_pace_set(clamp((int)flow_pace()+delta,0,3));
    else if(k==2)cfg[4]=4+clamp((int)flow_memory()+delta,0,20);
    else amb_walk_clock(amb_walk_unit(),delta>0);
    ambr.dirty=1;
}
static void flow_labels(unsigned k,char *label,char *value)
{
    static const char *const main[]={"PACE","CHANGE","MEMORY","AUTO"};
    static const char *const pace[]={"Slow","Steady","Moving","Fast","Custom"};
    static const char *const depth[]={"Subtle","Gentle","Wide","Endless"};
    static const char *const finish[]={"TAIL","HANDOFF","WRITTEN","AUTO FX"};
    const char *s=0,*name=main[k];
    unsigned bits=amb_controls.walk[5];
    if(ambr.page==7 && timing_tab){
        name=finish[k];
        if(!k){
            fmt_int(value,amb.release_ms/1000);
            static const char *const q[]={" s",".25 s",".5 s",".75 s"};
            str_cpy(value+str_len(value),q[amb.release_ms/250%4],8);
        }else if(k==1)s=bits&1?"Release":"Crossfade";
        else if(k==2)s=bits&4?"Keep":"Evolve";
        else s=bits&8?"Off":"On";
    }else if(ambr.page==7){
        name=amb_walk_labels[k];
        if(!k)s=amb_walk_clocks[amb_walk_unit()];
        else if(k==3)s=depth[flow_change()];
        else fmt_int(value,amb_walk_value(k));
    }else if(flow.explore){
        if(k>1){*label=*value=0;return;}
        name=k?"ENERGY":"PULSE";
        flow_point_t p=flow.explore==FLOW_AIM?flow.aim:flow.pending==2?flow.queued:flow.now;
        int a=k?p.y:p.x;
        s=k?(a<=-3?"More space":a<0?"Light pulse":a<4?"Steady drive":"Peak pressure"):
            (a<=-6?"Cut-up beat":a<=-3?"Broken beat":a<0?"Heartbeat":a<3?"Round toms":a<6?"Half time":"Steady beat");
    }else if(!k)s=pace[flow_pace()];
    else if(k==1)s=depth[flow_change()];
    else if(k==2){fmt_int(value,5*flow_memory());str_cpy(value+str_len(value),"%",2);}
    else s=amb_walk_value(0)?"On":"Off";
    str_cpy(label,name,16);
    if(s)str_cpy(value,s,24);
}
