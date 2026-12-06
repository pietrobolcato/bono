/* SPDX-License-Identifier: GPL-3.0-only */
/* Build once per onset or screen redraw. The rhythm counts only written
 * attacks. A repeated pitch consumes an attack but only one pool position. */
typedef struct {uint8_t notes[48],ordinal[16];unsigned count,attacks;} amb_phrase_pool_t;
static void amb_phrase_pool(unsigned k,unsigned order,unsigned spread,amb_phrase_pool_t *pool)
{
    const uint8_t *notes=amb.layer[k].notes;
    pool->count=pool->attacks=0;
    for(unsigned oct=0;oct<=spread;oct++)for(unsigned i=0;i<16;i++){
        if(!oct){pool->ordinal[i]=pool->attacks;pool->attacks+=!!notes[i];}
        if(notes[i])amb_pitch_insert(pool->notes,&pool->count,notes[i]+12*oct,order);
    }
}
static unsigned amb_phrase_pitch(const amb_phrase_pool_t *pool,unsigned pulse,unsigned order,unsigned k)
{
    unsigned pos=(pulse>>4)*pool->attacks+pool->ordinal[pulse&15];
    return pool->notes[amb_arp_index(order,pos,pool->count,amb.policy.seed+pulse*13+k)];
}

/* Chord replies begin at the written note and walk the live voicing.
 * Fold at the MIDI limits rather than producing a repeated edge note. */
static unsigned amb_chord_pitch(unsigned k,unsigned root,unsigned hit,unsigned hits,unsigned order,unsigned slot)
{
    int pitch=root;
    for(unsigned i=1;i<=hit;i++){
        int down=order==ARP_DOWN || order==ARP_DOWN_UP;
        if((order==ARP_UP_DOWN || order==ARP_DOWN_UP) && 2*i>hits)down=!down;
        if(order==ARP_RANDOM)down=amb_hash(amb.policy.seed+slot*31+i+k)&1;
        int distance=13;
        for(unsigned j=0;j<4;j++){
            unsigned voice=order==ARP_PLAYED?(i-1)%4:j;
            int note=ambr.voicing[voice];
            if(!note)continue;
            int d=((down?pitch-note:note-pitch)+132)%12;
            if(!d)d=12;
            if(d<distance)distance=d;
        }
        if(distance==13)return root;
        pitch+=down?-distance:distance;
        if(pitch>127)pitch-=12;
        if(pitch<1)pitch+=12;
    }
    return pitch;
}
static unsigned amb_manual_order(unsigned k)
{return amb_routed(k,ROUTE_ARP_ORDER,amb_controls.manual_arp[k].order,0,ARP_ORDERS-1);}
static unsigned amb_manual_style(unsigned k)
{return amb_arp_switch(k,ROUTE_ARP_STYLE,amb_controls.manual_arp[k].style);}
static unsigned amb_manual_amount(unsigned k,unsigned chord)
{return amb_routed(k,chord?ROUTE_ARP_HITS:ROUTE_ARP_RANGE,amb_controls.manual_arp[k].amount,0,2);}

static void amb_manual_arp_onset(unsigned k,unsigned pulse,unsigned speed,unsigned bar)
{
    amb_layer_t *l=&amb.layer[k];
    struct amb_manual_run *run=&manual_run[k];
    unsigned slot=pulse&15,chord=amb_manual_style(k);
    unsigned amount=amb_manual_amount(k,chord);
    unsigned note=l->notes[slot];
    if(!chord){
        amb_phrase_pool_t pool;unsigned order=amb_manual_order(k);
        amb_phrase_pool(k,order,amount,&pool);
        note=amb_phrase_pitch(&pool,pulse,order,k);
    }
    note=amb_routed(k,ROUTE_NOTE,note,1,127);
    unsigned velocity=amb_routed(k,ROUTE_VEL,l->velocity[slot],1,127);
    unsigned duration=(FS*60u/(4u*amb.global[G_BPM]))<<speed;
    if(!speed && (pulse&1))duration-=duration*amb_routed(k,ROUTE_SWING,l->swing,0,100)/200;
    unsigned hits=chord?amount+2:1;
    run->countdown=run->interval=duration/hits;
    run->left=hits-1;run->hits=hits;run->anchor=note;run->velocity=velocity;run->slot=slot;
    note=bono_phrase_note(k,note,bar);
    if(amb_acid(l) || (amb_mono_role(l) && l->drums[3])){
        amb_acid_step(k,note,velocity,speed,(l->drums[3]>>slot)&1);
        if(chord)ambr.off[k]=run->interval;
    }else{amb_release(k);amb_note(k,note,velocity,run->interval);}
}
static void amb_manual_arp_tick(unsigned k,unsigned n)
{
    struct amb_manual_run *run=&manual_run[k];
    const amb_layer_t *l=&amb.layer[k];
    if(l->generated || (ensemble_stop_mask&(1u<<k)) || l->base[P_MUTE] || ambr.handoff[k] ||
       trk[k].engine!=l->engine || (ambr.solo>=0 && ambr.solo!=(int)k) || !l->notes[run->slot]){
        run->left=0;return;
    }
    if(run->countdown>n){run->countdown-=n;return;}
    unsigned note=amb_chord_pitch(k,run->anchor,run->hits-run->left,run->hits,amb_manual_order(k),run->slot);
    amb_release(k);amb_note(k,bono_phrase_note(k,note,(ambr.step?ambr.step-1:0)/16),run->velocity,run->interval);
    run->left--;run->countdown+=run->interval-n;
}
