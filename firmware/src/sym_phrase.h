// SPDX-License-Identifier: GPL-3.0-only
// Substitute one unlocked line for a short exchange. The written score,
// patch, locks and both sequencer clocks are left intact.
static int duet_allowed(unsigned k){
    amb_layer_t *a=amb.layer+k;
    if((amb_sound_locks()|ensemble_stop_mask)&(1u<<k))return 0;
    if(ambr.handoff[k] || a->base[P_MUTE] || a->level<30 || trk[k].engine!=a->engine)return 0;
    if(a->role!=0 && a->role!=2 && a->role!=7)return 0;
    if(a->base[P_TRANS]<-7 || amb_acid(a))return 0;
#if SYM_DEVICE==2
    if(bono_part(k)!=2 && bono_part(k)!=3)return 0;
#endif
    return 1;
}
static void duet_bar(void){
    if(!duet.ready)return;
    if(!amb_walk_value(0) || ambr.loading || recall_bar || ambr.solo>=0){
        sy_clear_phrase();return;
    }
    duet.bar=duet.offer;sy_direction=duet.bar.guide.word;
    unsigned was=duet.seat;duet.seat=0;
    if(duet.bar.guide.shape){
        int best=-1;
        for(int k=0;k<4;k++){
            if(!duet_allowed(k))continue;
            amb_layer_t *a=amb.layer+k;
            int score=(a->role==2?45:a->role==7?40:20)+a->level/7+(k==2?8:0)+(was==k+1?6:0);
#if SYM_DEVICE==2
            if(bono_part(k)==2)score+=35;
#endif
            if(score>best)duet.seat=k+1,best=score;
        }
    }
    if(duet.seat && !was){
        unsigned k=duet.seat-1;
#if SYM_DEVICE==2
        bono_release(k);
#endif
        amb_release(k);
    }
}
static int duet_voice(unsigned k,unsigned step){
    if(!duet_allowed(k)||ambr.solo>=0||recall_bar||ambr.loading||!amb_walk_value(0))return 0;
    unsigned slot=step&15u,bar=step>>4;
    const sy_route_t *g=&duet.bar;
    // An upbeat pickup, an answer with a long rest, a broken line,
    // and a floating answer. The second bar leaves out the middle.
    static const uint8_t time[][4]={{1,6,10,14},{0,3,9,12},{2,5,8,15},{0,6,11,14}};
    int i=0;
    while(i<4 && time[g->guide.shape-1][i]!=slot)i++;
    if(i==4 || (i==3&&g->guide.y<2) || (i==1&&(bar&1)))return 1;
#if SYM_DEVICE==2
    // One short phrase each two bars. Keep long onsets on slow voices.
    if((bar&1) && i!=2)return 1;
    if((bar&3)==2 && i==1)return 1;
#endif
    if(g->guide.y< -3 && i==2 && (bar&1))return 1;
    unsigned index=(i+((bar&1)?2:0))&3;
    int note=g->pitch[index];
    if(note<36||note>95)return 1;
    while(note>74)note-=12;
    while(note<52)note+=12;
    unsigned tick=FS*15u/amb.global[G_BPM];
    unsigned hold=i==3?1:i==0?3:i==1?2:4;
#if SYM_DEVICE==2
    if(amb.layer[k].base[P_ATK]>=35)hold=i==0?5:4;
    else hold=1+(i==0 && !(bar&1));
#endif
    unsigned vel=(i==0?78:i==2?70:58)+g->guide.y;
#if SYM_DEVICE==1
    hold+=i==2; vel+=6;
#endif
#if SYM_DEVICE==2
    vel=vel*4/5;
    // Let bright, fast stabs sit back. A quiet note trails the call.
    if(amb.layer[k].base[P_ATK]<15)vel=vel*(bar&1?65:83)/100;
#endif
    amb_release(k);
    duet.note=note;
    amb_note(k,clamp(note-amb.layer[k].base[P_TRANS],24,97),vel,tick*hold*9/10);
    duet.note=0;duet.played++;
    return 1;
}
