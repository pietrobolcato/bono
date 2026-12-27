/* SPDX-License-Identifier: GPL-3.0-only */
/* Resolve the real step, including Interplay and density. A follower may
 * yield to the other parts. Bass always keeps its opening pulse. */
static acid_hit_t acid_event(unsigned k,unsigned step)
{
    unsigned slot=step&15;
    if(bono_follows(k) && (slot || amb.layer[k].role!=3)){
        unsigned style=amb_layer_score(k)->policy.active[2];
        if(!bono_allow_hit(k,step,style))return (acid_hit_t){0};
        if(style==AMB_STAGGER && amb.layer[k].role!=3)slot=(slot+16-3*k)&15;
    }
    acid_hit_t hit=acid_hit(acid_current(k),slot);
    if(hit.note && !amb_keep_onset(k,step))hit.note=0;
    if(!hit.note)return (acid_hit_t){0};
    return hit;
}
static void acid_play(unsigned k,unsigned step)
{
    unsigned slot=step&15,bit=1u<<slot;
    acid_hit_t h=acid_event(k,step);
    ambr.playhead_valid[k]=ambr.recent_valid[k]=1;
    ambr.playhead[k]=slot;
    ambr.recent[k][slot]=h.note;ambr.recent_vel[k][slot]=h.velocity;
    if(!ambr.held_n[k] || ambr.held[k][0]==h.note)h.slide=0;
    ambr.recent_slide[k]=(ambr.recent_slide[k]&~bit)|(h.slide?bit:0);
    acid_part[k].heard|=bit;
    if(h.note)amb_acid_step(k,h.note,h.velocity,0,h.slide);
    else amb_release(k);
}
static void acid_capture(unsigned k)
{
    amb_layer_t *l=&amb.layer[k];
    if(!acid_overwrite(k)){
        for(unsigned i=0;i<16;i++)if(l->notes[i]){
            acid_confirm=k+1;acid_confirm_at=fm1_ms;
            amb_say("REPLACE GRID? REC AGAIN");return;
        }
    }
    /* Record completed onsets verbatim. Fill only the remainder from this
     * bar's sounding settings, never from pending edits or the next bar. */
    ambr.loading=1;
    unsigned first=song.playing && ambr.step?(ambr.step-1)&~15u:0;
    uint16_t slides=0;
    for(unsigned i=0;i<16;i++){
        unsigned bit=1u<<i;
        acid_hit_t h;
        if(song.playing && (acid_part[k].heard&bit))
            h=(acid_hit_t){ambr.recent[k][i],ambr.recent_vel[k][i],!!(ambr.recent_slide[k]&bit)};
        else h=acid_event(k,first+i);
        l->notes[i]=h.note;l->velocity[i]=h.velocity;
        if(h.slide)slides|=bit;
    }
    for(unsigned i=0;i<16;i++)if(!l->notes[(i+15)&15])slides&=~(1u<<i);
    l->drums[3]=slides;l->speed=0;l->generated=0;
    amb_controls.groove[k]=BONO_GRID;amb_controls.motion[k]=0;
    amb_controls.groove_shift[k]=0;amb_controls.section[k]&=~BONO_FOLLOW;
    amb_controls.melody[k]=amb_controls.manual_arp[k].enabled=0;
    memset(&melody_pass[k],0,sizeof melody_pass[k]);manual_run[k].left=0;
    ambr.recording=ambr.bank=0;acid_clear(k);flow_edit(k);
    ambr.loading=0;amb_say("MY GRID / MANUAL");
}
