// SPDX-License-Identifier: GPL-3.0-only
/* Included after the instrument. The audio ISR is the sole owner of link
 * state. The USB producer hands off small complete messages, never MIDI notes. */
#include "sym_wire.h"
static Wire sy_queue[8];
/* Local analogue only. USB has already copied the master. A quiet start
 * never leaks the first attack. Live changes ramp over 256 frames. */
static int sy_atten;
static __attribute__((noinline)) int sy_dac(int32_t *out,unsigned n){
    if(sy_quiet==2 && song.playing)sy_quiet=0;
    int target=sy_quiet?256:0;
    int a=sy_atten;
    if(a==target){
        if(a)memset(out,0,2*n*sizeof *out);
        return a;
    }
    int step=target?1:-1;
    /* Each 32-frame control block divides the ramp exactly. */
    for(unsigned i=0;i<n;i++){
        a+=step;
        out[2*i]=out[2*i]*(256-a)>>8;
        out[2*i+1]=out[2*i+1]*(256-a)>>8;
    }
    sy_atten=a;
    return 0;
}
static struct {
    uint32_t hello,last,report;
    uint16_t mask,chord;
    int8_t shift;
    uint8_t ready,on,bpm,focus,echo,who,ticket,lastTicket,lane,origin;
    uint8_t level[4],col[4];
    int correction;
} sy __attribute__((section(".pool")));
static __attribute__((noinline)) void sy_receive(const uint8_t*src,unsigned n){
    Wire w;
    if(n!=sizeof w||sy_w-sy_r>=8)return;
    memcpy(&w,src,sizeof w);
    if(!valid_wire(&w,SYM_DEVICE)||w.op<SW_QUERY||w.op>SW_DIALOGUE)return;
    sy_queue[sy_w&7]=w;RING_PUBLISH();sy_w++;
}
static __attribute__((noinline)) void sy_tx(Wire w){
    if(mo_w-mo_r>MQ-5)return;
    const uint8_t*p=(const uint8_t*)&w;
    for(unsigned k=0;k<15;k+=3)
        midi_out_event((k==12?7u:4u)|p[k]<<8|p[k+1]<<16|(unsigned)p[k+2]<<24);
}
static int sy_phase(void){
    if(!ambr.step)return 0;
    return ((ambr.step-1u)&15u)*1024u+sy_accum*1024u/(FS*15u);
}
static __attribute__((noinline)) void sy_process(void){
    while(sy_w!=sy_r){
        Wire w=sy_queue[sy_r&7];RING_PUBLISH();sy_r++;
        uint8_t*q=w.d;
        if(w.op==SW_QUERY&&q[0]==1){
            sy.ready=1;sy.hello=fm1_ms;
            sy_tx(wire(SYM_DEVICE,SW_ID,1,song.playing,amb.global[G_BPM]-35,sy.on,amb.key,1,1,0));
        }else if(w.op==SW_RUN&&sy.ready&&fm1_ms-sy.hello<3000&&q[1]<=1&&
                 !song.playing&&!song.g[G_CLOCK]&&!ambr.loading&&!sy.on){
            unsigned bpm=q[0]+35+q[1]*128;if(bpm>180)continue;
            memset(&duet,0,sizeof duet);sy_direction=0;duet.enabled=q[3]==1;
            sy_quiet=q[2]==1;
            if(sy_quiet)sy_atten=256;
            sy.ready=0;sy.origin=amb.global[G_BPM];sy.bpm=bpm;sy.last=fm1_ms;sy.on=1;
            for(int j=0;j<4;j++){sy.level[j]=100;sy.col[j]=64;}
            ambr.last_play=0;ambr.step=ambr.phase=sy_accum=0;seq_start();
        }else if(sy.on){
            if(w.op==SW_LEAVE||w.op==SW_STOP){
                if(w.op==SW_STOP)seq_stop();
                sy_quiet=(w.op==SW_STOP&&sy_quiet)?2:0;

                if(amb.global[G_BPM]==sy.bpm)amb.global[G_BPM]=sy.origin;
                sy_clear_phrase();memset(&sy,0,sizeof sy);sy_hold=0;syncAdvance=-1;continue;
            }
            if(w.op==SW_DIALOGUE && duet.enabled &&  q[0]<=16 && q[1]<=16 && q[2]<=8 && (q[3]&7)<5 && (q[3]>>3)<5){
                duet.offer=(sy_route_t){.guide={.x=q[0]-8,.y=q[1]-8,.weight=q[2],.shape=q[3]&7},q[3]>>3,{q[4],q[5],q[6],q[7]}};
                duet.stamp=fm1_ms;duet.ready=1;
            }else if(w.op==SW_SYNC&& (q[3]&15)<=12){
                unsigned bpm=q[2]+35+((q[3]&16)?128:0);
                if(bpm>180||get14(q+4)>4095||get14(q+6)>4095)continue;
                sy.last=fm1_ms;sy.bpm=bpm;sy.shift=(q[3]&15)-6;
                sy.mask=get14(q+4);sy.chord=get14(q+6);
                int base=CTL*(int)bpm;
                sy.correction=steer((int)get14(q)-sy_phase(),base)-base;
            }else if(w.op==SW_PARTS){
                for(int k=0;k<4;k++){sy.level[k]=clamp(q[k],12,116);sy.col[k]=clamp(q[4+k],32,96);}
            }else if(w.op==SW_ANSWER){
                sy_quiet=q[4]==1;
                sy.focus=q[0]&1;sy_hold=q[0]&2;
                // The desk also pauses Auto during a handoff. Only an explicit
                // player hold cancels the phrase that should cross that handoff.
                if(q[5] && duet.ready)sy_clear_phrase();
                if(!q[2])sy.echo=0;
                else if(q[1]<4&&q[2]>=30&&q[2]<=94&&q[3]&&q[3]!=sy.lastTicket){
                    sy.who=q[1];sy.echo=q[2];sy.ticket=q[3];
                }
            }
        }
    }
    if(!sy.on)return;
    if(duet.ready && (!amb_walk_value(0) || fm1_ms-duet.stamp>480 || fm1_ms-sy.last>500))
        sy_clear_phrase();
    /* A lost private monitor must not start playing through the room.
     * Keep release tails silent until the next local performance. */
    if(sy_quiet && (!song.playing || fm1_ms-sy.last>2000)){
        if(song.playing)seq_stop();
        sy_quiet=2;
        if(amb.global[G_BPM]==sy.bpm)amb.global[G_BPM]=sy.origin;
        sy_clear_phrase();memset(&sy,0,sizeof sy);syncAdvance=-1;sy_hold=0;return;
    }
    if(fm1_ms-sy.last>500){
        sy.correction=0;sy_hold=0;sy.echo=0;
        for(int k=0;k<4;k++){sy.level[k]=100;sy.col[k]=64;}
        if(fm1_ms-sy.last>2000||!song.playing){
            sy_clear_phrase();memset(&sy,0,sizeof sy);syncAdvance=-1;return;
        }
    }
    if(!song.playing && fm1_ms-sy.last<500){
        sy_clear_phrase();memset(&sy,0,sizeof sy);syncAdvance=-1;sy_hold=0;return;
    }
    amb.global[G_BPM]=sy.bpm;syncAdvance=CTL*sy.bpm+sy.correction;
    if(fm1_ms-sy.report>=40){
        sy.report=fm1_ms;
        int k=sy.lane++&3;
        if(!k && duet.enabled){
#if SYM_DEVICE==1
            compass_move_t m=compass_current();
            int x=clamp(compass_light(&m)/12,-8,8),y=clamp(explore_activity(&m)/2,-8,8),phase=m.stage;
#else
            int x=flow.now.x,y=flow.now.y,phase=flow.now.phase;
#endif
            sy_tx(wire(SYM_DEVICE,SW_STATE,8+x,8+y,phase,duet.seat,duet.played,duet.changed,duet.bar.pocket,0));
        }
        amb_layer_t*l=&amb.layer[k];
        int pc[4],ch=0;unsigned n=amb_chord_tones(amb_pool(),amb.key,amb.chord,pc);
        for(unsigned j=0;j<n;j++)ch|=1<<pc[j];
        sy_tx(wire(SYM_DEVICE,SW_SCALE,amb.key,amb_pool(),amb_pool()>>7,ch,ch>>7,amb.chord,amb_sound_locks()|(sy_quiet?64:0),sy.lastTicket));
        sy_tx(wire(SYM_DEVICE,SW_LANE,k,l->role,l->patch,l->level,l->base[P_TRANS]+64,!l->generated,sy_phase(),sy_phase()>>7));
    }
}
static int sy_near(int n,int mask){
    for(int j=0;j<7;j++){
        if(mask&(1<<((n+j)%12)))return n+j;
        if(mask&(1<<((n+12-j)%12)))return n-j;
    }
    return n;
}
static __attribute__((noinline)) void sym_pitch(unsigned k,int32_t *pitch,unsigned velocity,int fixed){
    if(!sy.on||k>=4||!velocity)return;
    int n=(*pitch+8)/16,played=n,answer=0,role=amb.layer[k].role;
    if(!fixed&&role!=4&&role!=5&&role!=6&&n>=10&&n<=115&&!(amb_sound_locks()>>k&1)){
        played=duet.note?duet.note:n+sy.shift;
        if(sy.echo&&sy.who==k){played=sy.echo;sy.echo=0;answer=sy.lastTicket=sy.ticket;}
        if(sy.mask)played=sy_near(played,sy.mask);
        if(sy.focus&&!answer&&(role==1||role==3)){
            int alt=sy_near(played,sy.chord);
            if(alt-played<=2&&played-alt<=2)played=alt;
        }
        played=clamp(played,12,113);*pitch+=(played-n)*16;
    }
    sy_tx(wire(SYM_DEVICE,SW_NOTE,k,played,velocity,answer,role,amb.layer[k].patch,!!duet.note,0));
}
static __attribute__((noinline)) void sym_colour(unsigned k,int16_t *level,int16_t *cut){
    if(!sy.on||k>=4||(amb_sound_locks()>>k&1))return;
    *level=clamp((*level*sy.level[k]+50)/100,0,127);
    *cut=clamp(*cut+sy.col[k]-64,0,127);
}
