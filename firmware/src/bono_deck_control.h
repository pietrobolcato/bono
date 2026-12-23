/* SPDX-License-Identifier: GPL-3.0-only */
/* One turn of a relative encoder is a direction, not an absolute knob
 * position. Only K1 and K2 latch. The other gestures end by themselves. */
static int deck_kit(unsigned k)
{
    return trk[k].engine==ENGI_DRUM && !trk[k].p[P_MUTE] &&
           (ambr.solo<0 || ambr.solo==(int)k) && !ambr.handoff[k] && !(ensemble_stop_mask&(1u<<k));
}
static void deck_turn(unsigned k,int d)
{
    if(k==0)deck.floor=clamp(deck.floor+d,-16,16);
    else if(k==1)deck.filter=clamp(deck.filter+d,-16,16);
    else if(!song.playing)amb_say("PRESS PLAY FIRST");
    else if(k==2)deck.send=d<0?-1:1;
    else if(d<0)deck.request=-1;
    else{
        for(unsigned k=0;k<4;k++){
            if(deck_kit(k) && !bono_part(k)){deck.request=1;return;}
        }
        amb_say("NO ACTIVE KIT");
    }
}
static void deck_attack(unsigned k)
{
    if(k>=4 || bono_part(k)<2 || amb.layer[k].role==3 || amb.layer[k].role==4)return;
    deck.armed=0;deck.capture=k+1;
    deck.hp=deck.tone=0;deck.tap=0;
    unsigned beat=FS*60u/amb.global[G_BPM];
    deck.interval=beat*3/(deck.throwing>0?4:8);
    deck.len=deck.throwing>0?DECK_N:3300;
    if(2*deck.len+64>deck.interval)deck.len=(deck.interval-64)/2;
    deck.echo=1;
}
static __attribute__((noinline)) void deck_clock(unsigned phase)
{
    int move=deck.request,send=deck.send;
    if(send){
        deck.send=0;
        if(!deck.echo){deck.throwing=send;deck.armed=1;deck.timeout=bono_time.bar+2;}
    }
    if(deck.armed && bono_time.bar==deck.timeout)deck.throwing=deck.armed=0;
    if(deck.fill && bono_time.bar==deck.end)deck.fill=deck.roll=deck.drop=0;
    if(move){
        deck.request=0;
        if(!deck.roll && !deck.drop){
            deck.hits=0;deck.slot=255;
            deck.fill=move;
            /* A very late cue gets a full bar. Never squeeze a gesture
             * into the last few milliseconds of the current bar. */
            deck.end=bono_time.bar+1+(phase>49152);
        }
    }
    int x=deck.floor;
    if(!x && !deck.fill){
        if(deck.active){
            deck.active=deck.kit=0;
            memset(deck.gain,0,sizeof deck.gain);
        }
        return;
    }
    deck.active=1;
    unsigned part[4],first=4;
    deck.kit=0;
    for(unsigned k=0;k<4;k++){
        part[k]=bono_part(k);
        if(!part[k] && deck_kit(k)){
            deck.kit|=1u<<k;
            if(first==4)first=k;
        }
    }
    if(deck.fill>0 && !deck.kit)deck.fill=deck.roll=0;
    if(deck.fill && deck.end==bono_time.bar+1){
        if(deck.fill<0)deck.drop=phase>=49152;
        else{
            unsigned slot=phase>>11,div=slot<16?4:slot<24?2:1;
            if(slot<30 && slot%div==0 && slot!=deck.slot && (phase&2047)<128){
                unsigned k=first;
                deck.slot=slot;deck.hits++;
                deck.roll=0;
                trk_note_on(&trk[k],38,(slot%4?70:88)+slot/2);
                deck.roll=1u<<k;
            }
        }
    }
    for(unsigned k=0;k<4;k++){
        deck.gain[k]=part[k]>=2?clamp(x,0,16):deck.drop?16:
                     part[k]==1?clamp(-x*2+(deck.roll?8:0),0,16):clamp(-x-6,0,10)/2;
    }
}
