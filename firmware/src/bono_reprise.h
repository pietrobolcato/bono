/* SPDX-License-Identifier: GPL-3.0-only */
/* A distinctive part can sit out several chapters. The playing layer always
 * owns its real sound and source, so a save takes the audible arrangement.
 * These keepsakes exist only for this performance. */
typedef struct {
    int16_t base[P_COUNT];
    acid_line_t phrase;
    uint32_t wait;
    uint8_t role,patch,engine,source,trim,round;
    int8_t shift;
} refrain_t;
static struct {
    refrain_t part[4];
    uint8_t own,away,fade,rise,rest,left,loop;
} voices;

static int refrain_enabled(void)
{
    return amb_walk_value(0) && flow_change()==3 && bono_scope()==BONO_BOTH;
}
static void refrain_cancel(unsigned k)
{
    unsigned bit=1u<<k;
    voices.loop&=~bit;
    voices.own&=~bit;voices.away&=~bit;voices.fade&=~bit;voices.rise&=~bit;
}
static unsigned refrain_hold(void)
{
    return voices.own && refrain_enabled()?((voices.own&~voices.away)|voices.fade|voices.rise):0;
}
static int refrain_free(unsigned k)
{
    const amb_layer_t *l=amb.layer+k;
    unsigned g=amb_controls.groove[k];
    if(!l->level || l->base[P_MUTE] || !l->generated || l->role==6 || l->role==4 ||
       l->mode==AMB_ARP || l->mode==AMB_CHANT || flow.cool[k] || ambr.handoff[k] ||
       ambr.fade_slot[k] || bono_mix.guest==k+1 || acid_part[k].next.phrase ||
       ((amb_travel_guard()|ensemble_stop_mask)&(1u<<k)))return 0;
    if(g && !amb_controls.motion[k])return 0;
    if(g==BONO_GRID && (amb_controls.walk[5]&4))return 0;
    /* A chosen section and explicit Follow are arrangements in their own right. */
    if(g && ((amb_controls.section[k]&4) || (g<BONO_GRID && (amb_controls.section[k]&3))))return 0;
#ifdef SYM_DEVICE
    if(duet.seat==k+1)return 0;
#endif
    return 1;
}
static int refrain_signature(unsigned k)
{
    const amb_layer_t *l=amb.layer+k;
    return acid_active(k) || amb_acid(l) || bono_solar(l) || bono_opera(l) ||
        (l->role==3 && l->patch==19) || (l->role==7 && l->base[P_GLIDE]>=48);
}
/* Give the stand-in a part it can play. A bass stays on the low pulse. A
 * former acid lead borrows the current hook. Written grids never get rewritten. */
static __attribute__((noinline)) void refrain_exchange(unsigned k)
{
    unsigned bit=1u<<k,back=voices.away&bit;
    refrain_t *r=&voices.part[k];
    amb_layer_t *l=amb.layer+k;
    unsigned role=l->role;
    unsigned hash=amb_hash(amb.policy.seed+flow.serial*17u+k*137u);
    unsigned patch=back?r->patch:bono_ranked_patch(k,l,role,1+hash%3,1);
    if(!back && patch==l->patch)return;
    if(!back){
        /* Capture the latest voicing, including any edits since the opening.
         * Faders, live FX, grid data and layer controls stay in the layer. */
        r->patch=l->patch;r->engine=l->engine;
        memcpy(r->base,l->base,sizeof r->base);
        r->source=amb_controls.groove[k];r->shift=amb_controls.groove_shift[k];
        r->trim=amb_controls.swap[k]&BONO_SUB_TRIM;
        r->phrase=acid_read(&amb_controls,k);
    }
    amb_sound_change(k);
    bono_swap_voice(k,role,patch);
    if(back){
        l->patch=patch;l->engine=r->engine;
        memcpy(l->base,r->base,sizeof l->base);
        amb_controls.swap[k]=(amb_controls.swap[k]&~BONO_SUB_TRIM)|r->trim;
        amb_controls.groove[k]=r->source;
        amb_controls.groove_shift[k]=r->shift;
        if(acid_active(k))acid_part[k].live=r->phrase;
        r->wait=39000+hash%34000;
    }else{
        amb_layer_t next=*l;
        amb_fill_patch(&next,amb.key,k,role,patch);
        next.base[P_PAN]=l->base[P_PAN];
        if(r->source>=BONO_ACID){
            unsigned bank=role==3?flow.now.sub:flow.now.hook;
            amb_controls.groove[k]=1+bank*4+(role==3?1:2);
            amb_controls.groove_shift[k]=0;
            acid_clear(k);
        }
        if(role==7){
            next.base[P_REL]=clamp(next.base[P_REL],24,66);
            next.base[P_FCUT]=clamp(next.base[P_FCUT],35,84);
            next.base[P_LEVEL]=clamp(next.base[P_LEVEL]-8,1,116);
        }
        l->patch=next.patch;l->engine=next.engine;
        memcpy(l->base,next.base,sizeof l->base);
        /* Elapsed musical time, accumulated only at downbeats. A long absence
         * should still be a long absence on a fast two-bar clock. */
        voices.left=1;r->round++;
        unsigned seconds=r->round%3==2?585+hash%60:125+hash%112;
        r->wait=1000*(seconds+(20-flow_memory())*4);
    }
    bono_mix.colour[k]=0;
    voices.away^=bit;voices.rise=bit;voices.rest=8;
    flow.blocked|=bit;flow.cool[k]=2;
    ambr.recent_valid[k]=0;ambr.dirty=1;
    memset(ride+k,0,sizeof *ride);
    ++amb_base_revision[k];
    if(!ambr.handoff[k])amb_apply_patch(k);
}
/* Runs once per downbeat. Only an actual automatic move can offer a swap.
 * Give one player a whole bar to withdraw. Recheck on the destination beat
 * so a last-moment lock, edit, solo or recall wins. */
static __attribute__((noinline)) void refrain_bar(void)
{
    unsigned fading=voices.fade;
    voices.fade=voices.rise=0;
    if(!voices.own && flow.pending!=1)return;
    if(!refrain_enabled() || ambr.solo>=0 || travel.ready || amb_pending_ready || recall_bar ||
       flow.pending==2 || flow.pick || flow.explore==FLOW_AIM)return;
    /* A lock already in place at the end of a scored opening holds the
     * written cycle. Holding only the last step can latch a silent bar. */
    if(!flow.serial && flow.pending==1)voices.loop=amb_sound_locks();
    if(voices.rest)voices.rest--;
    /* Only one departure per breakdown, however many voices are waiting. */
    if(flow.pending==1 && !flow.queued.age)voices.left=0;
    unsigned ms=240000u/amb.global[G_BPM];
    unsigned best=0,choice=0;
    for(unsigned k=0;k<4;k++){
        unsigned bit=1u<<k;
        refrain_t *r=&voices.part[k];
        if((voices.own&bit) && r->role!=amb.layer[k].role)refrain_cancel(k);
        /* Count whole bars even through other voices' tails and temporary
         * holds. Only a free layer may actually change. */
        if((voices.own&bit) && r->wait)r->wait=r->wait>ms?r->wait-ms:0;
        if(flow.pending!=1 && !(fading&bit))continue;
        if(!refrain_free(k))continue;
        if(!(voices.own&bit)){
            if(!refrain_signature(k))continue;
            r->role=amb.layer[k].role;r->round=0;
            r->wait=12000+amb_hash(amb.policy.seed+113*k)%16000;
            voices.own|=bit;
        }
        unsigned away=voices.away&bit;
        if(fading&bit){
            if(!amb_tail_any() && (!away || flow_memory()))refrain_exchange(k);
            return;
        }
        if(flow.pending!=1 || r->wait || voices.rest || amb_tail_any() || space.mode ||
           deck.roll || deck.fill || flow.serial<7)continue;
        if(away){
            if(!flow_memory() || flow.queued.phase!=FLOW_RETURN)continue;
        }else if(voices.left || flow.queued.phase!=FLOW_SPACE)continue;
        unsigned score=1+(amb_hash(flow.serial+47*k)&7)+(acid_active(k)?16:0);
        if(!r->round)score+=32;
        if(score>best){best=score;choice=bit;}
    }
    if(choice && !fading)voices.fade=choice;
}
