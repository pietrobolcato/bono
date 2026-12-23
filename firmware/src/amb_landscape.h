/* SPDX-License-Identifier: GPL-3.0-only
 * Live HOME arrangement. Musical time drives colour and harmony independently
 * of encoder speed. The piece itself holds the audible edits, so SAVE captures
 * the current arrangement and recall starts a fresh performance from it. */
#define AMB_TRAVEL_RANGE 18
static struct {
    volatile int32_t wanted;

    int8_t colour;
    uint8_t ready, paused;

    amb_layer_t origin[4];
    uint32_t turned_ms;
    uint8_t indicator, guarded_layers;
    uint8_t distance, pending_layers, anchor, previous_sound[4];
    int8_t direction;
    uint32_t chapter, focused_chapter[4], focused_role[4], focused_moves[4];
    amb_walk_t walk;
} travel;

static uint8_t timing_tab,role_pending;
static uint32_t role_serial;
static const char *const timing_names[]={"Movement","Handoffs"};
static void flow_stop(void);
static void bono_end_visit(void);
static void amb_stop_automatic_changes(void)
{
    bono_end_visit();
    flow_stop();
    amb_paused_rhythm_bar=ambr.step/16;
    if(amb_notices.travel){
        travel.paused=1;
        travel.pending_layers=0;
    }
    amb_notices.tail=amb_notices.head;
    amb_notices.showing=0;

}
static unsigned amb_travel_guard(void)
{
    return ((ambr.evolve_open || ambr.evolve_queued)?1u<<ambr.evolve_layer:0)|amb_sound_locks()|(ambr.view==1?1u<<ambr.edit_layer:0);
}
static int amb_endless(void){return (amb_controls.walk[5]&2)!=0;}
static const char *amb_landscape_name(int position)
{
    if(position<=-12)return "DARK / DRIVEN";
    if(position<=-5)return "SHADOW / GRAIN";
    if(position<0)return "WARM / CLOSE";
    if(position>=12)return "BRIGHT / OPEN";
    if(position>=5)return "LIGHT / AIR";
    return position?"CLEAR / WIDE":"ORIGINAL COLOUR";
}
static void amb_landscape_apply(unsigned k,const amb_layer_t *sound)
{
    amb_layer_t *l=&amb.layer[k];
    amb_fresh_sound(k);
    int mute=l->base[P_MUTE];
    bono_swap_voice(k,sound->role,sound->patch);
    if(l->role!=sound->role){l->role=sound->role;l->mode=sound->mode;l->density=sound->density;}
    memcpy(l->base,sound->base,sizeof l->base);l->patch=sound->patch;l->engine=sound->engine;
    l->base[P_MUTE]=mute;
    memcpy(l->macro,sound->macro,sizeof l->macro);
    l->lfo_dest=sound->lfo_dest;l->lfo_depth=sound->lfo_depth;
    if(!ambr.handoff[k])amb_apply_patch(k);
}

static void amb_replace_role(unsigned k,unsigned role,unsigned patch)
{
    amb_layer_t *l=&amb.layer[k];
    bono_new_sound(k);
    amb_layer_t next={0};
    next.mode=role==0?3:2;next.speed=1;next.density=35;next.follow=100;
    unsigned donor=0;
    while(donor<4 && amb_reset_piece.layer[donor].role!=role)donor++;
    if(donor<4)next=amb_reset_piece.layer[donor];
    amb_fill_patch(&next,amb.key,k,role,role==6?0:patch);
    if(role==6)next.base[P_E0]=patch;
    amb_landscape_apply(k,&next);
    l->generated=1;l->speed=next.speed;l->follow=next.follow;
    l->swing=next.swing;l->fill=next.fill;l->mutation=next.mutation;
    amb_base_revision[k]++;
    ambr.recent_valid[k]=0;travel.previous_sound[k]=0;
    travel.pending_layers&=~(1u<<k);
}
/* One role-lane event, targeted at a particular seat in the ensemble. */
static unsigned amb_role_options(unsigned k)
{
    unsigned used=1u<<amb.layer[k].role,foundation=0;
    for(unsigned j=0;j<4;j++)if(j!=k){
        used|=1u<<amb.layer[j].role;
        if(!amb.layer[j].base[P_MUTE] && amb.layer[j].role<2)foundation=1;
    }
    return (foundation?255u:3u)&~used;
}
static int amb_role_proposal(unsigned k,unsigned dice,uint8_t *role,uint8_t *patch)
{
    if(amb.layer[k].role==6 && amb.layer[k].base[P_E0]==AMB_MIC_SOURCE)return 0;
    unsigned options=amb_role_options(k);
    for(unsigned n=0;n<8;n++){
        unsigned r=(dice+n)&7;
        if(!(options&(1u<<r)))continue;
        *role=r;*patch=(uint8_t)bono_fit_patch(k,&amb.layer[k],r,1+(dice>>8));
        return 1;
    }
    return 0;
}
static void amb_evolution_preview(void)
{
    unsigned k=ambr.evolve_layer;
    amb_layer_t *l=&amb.layer[k];
    ambr.evolve_role=l->role;
    ambr.evolve_patch=bono_fit_patch(k,l,l->role,1+travel.focused_moves[k]);
}
static void amb_commit_evolution(void)
{
    if(!ambr.evolve_queued)return;
    unsigned k=ambr.evolve_layer,role=ambr.evolve_role,patch=ambr.evolve_patch;
    amb_layer_t *l=&amb.layer[k];
    if(ambr.evolve_mode){
        if(role<8 && (amb_role_options(k)&(1u<<role))){
            travel.focused_role[k]++;
            amb_replace_role(k,role,patch);
        }
        else amb_say("Ensemble changed / try again");
    }else{
        travel.focused_moves[k]++;
        travel.previous_sound[k]=(role==6?l->base[P_E0]:l->patch)+1;
        amb_patch(k,role,patch);

    }
    ambr.evolve_open=ambr.evolve_queued=0;ambr.dirty=1;
}
