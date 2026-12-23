/* SPDX-License-Identifier: GPL-3.0-only */
/* A trip starts from the player's own four layers. Song saves capture the
 * audible patches and groove offsets, and become a fresh zero on recall. */
static const char *const bono_scopes[]={"Both","Groove","Sounds"};
static struct {
    int position;
    /* One visiting voice at a time. The next offer can reprise its predecessor. */
    amb_layer_t return_voice;
    uint32_t role_step;
    int return_colour;
    uint8_t attacks[4],last_patch[8];
    uint8_t guest,previous_layer,previous_role;
    int8_t home_groove[4];
    int colour[4];
    uint32_t arrival_end[4];
    uint8_t retry,edited,home_trim[4],foreground; /* layer 1..4, zero when unassigned */
} bono_mix __attribute__((section(".pool")));

static void amb_journey_recentre(void)
{
    ambr.loading=1;
    role_pending=pattern_pending=0;
    /* Cancel any remaining automatic return steps, including mid-phrase. */
    if(amb_journey_style()==WALK_FORWARD_ONLY && amb_notices.travel && travel.wanted<bono_mix.position)
        travel.wanted=amb_endless()?bono_mix.position:clamp(bono_mix.position,-2,4);
    ambr.loading=0;
}

static void bono_new_sound(unsigned k)
{
    if(bono_mix.guest==k+1)bono_mix.guest=0;
    bono_mix.colour[k]=0;
    if(travel.ready)bono_mix.edited|=1u<<k;
}

static void bono_end_visit(void)
{
    bono_mix.guest=bono_mix.previous_layer=0;
}
static int bono_shift(int value)
{
    /* Preserve distant arrangements in the signed byte already stored per layer. */
    return value<128?clamp(value,-2,127):16+(value-16)%112;
}
static unsigned bono_role_part(unsigned role)
{return role==4?0:role==3?1:role==1 || role==5?3:2;}
static const amb_layer_t *bono_starting_voice(unsigned k)
{
    return bono_mix.colour[k]?&travel.origin[k]:&amb.layer[k];
}
static unsigned bono_part(unsigned k)
{
    unsigned source=amb_controls.groove[k];
    if(amb.layer[k].generated && source && source<BONO_GRID)return (source-1)%4;
    const amb_layer_t *l=bono_starting_voice(k);
    if(l->role==0 && (bono_bed_patch(l->patch) || l->base[P_ATK]>=48))return 3;
    return bono_role_part(l->role);
}
/* Move a written note by degrees within the player's note pool. A sparse
 * pool uses octave answers. Releasing a note always uses its sounding key. */
static unsigned bono_phrase_note(unsigned k,unsigned note,unsigned bar)
{
    int shift=amb_controls.groove_shift[k];
    if(shift<16 || !amb_pitched(&amb.layer[k]) || amb.layer[k].role==6)return note;
    static const int8_t changes[][8]={
        {0,0,0,2,0,0,-1,0},
        {0,0,-2,-2,3,3,1,-1},
        {2,2,0,0,-3,-3,-1,0}
    };
    unsigned section=(unsigned)shift/16;
    int degrees=changes[(section-1)%3][bar&7];
    if(!degrees)return note;
    unsigned pool=amb_pool();
    int n=(int)note;
    if(__builtin_popcount(pool)<4){
        if(bono_part(k)!=2 || degrees<0)return note;
        return n<=115?n+12:note;
    }
    int dir=degrees<0?-1:1;
    while(degrees){
        n+=dir;
        if(n<1 || n>127)return note;
        if(pool&(1u<<((n+12-amb.key)%12)))degrees-=dir;
    }
    return n;
}

static int bono_sound_stage(unsigned k,int position)
{
    unsigned part=bono_part(k);
    if(position<0)return position==-1 && part==1?0:position;
    unsigned bank=(unsigned)position/4,within=position%4;
    if(part==0 && within && !bank)return within==1?1:4;
    unsigned threshold=part==0?2:part==1?3:4;
    return (int)(bank+(within>=threshold))*4;
}
static int bono_foreground_voice(unsigned k)
{
    const amb_layer_t *l=&amb.layer[k];
    return (l->role==0 || l->role==2 || l->role==7) && !amb_acid(l) && bono_part(k)==2;
}
/* Relative body of a single kick (35–140 Hz) and a single snare
 * (160–2200 Hz), measured at the same velocity and fader position.
 * Dust Steps can play recorded slices, so give it a neutral comparison. */
static int bono_drum_body_delta(unsigned lane,unsigned original,unsigned next)
{
    static const int8_t body[][11]={
        {-26,-24,-33,-30,-23,-26,-23,-25,-31,-20,-27}, /* kick */
        {-42,-46,-45,-52,-37,-39,-38,-40,-83,-33,-70}, /* snare */
        {-31,-34,-41,-35,-29,-33,-29,-21,-37,-28,-31}  /* kick attack, 160–2200 Hz */
    };
    if(original>=NELEM(body[0]) || next>=NELEM(body[0]))return 0;
    return body[lane][original]-body[lane][next];
}
/* Rank when a sound is due, using the original voices so a return trip
 * retraces the same choices. All arithmetic is outside the sample loop. */
static unsigned bono_ranked_patch(unsigned k,const amb_layer_t *origin,unsigned role,unsigned visit,int guest)
{
    unsigned original=origin->patch;
    int same_role=role==origin->role;
    if(role==6){
        static const uint8_t melodic[]={0,2,3,4,6};
        unsigned source=same_role?(unsigned)origin->base[P_E0]:255;
        if(source==AMB_MIC_SOURCE)return source;
        unsigned step=visit-1;
        if((source>=7 && source<=12) || (!same_role && bono_part(k)==0))
            return 7+(same_role?(source-7+1+step%5):step)%6;
        for(unsigned i=0;same_role && i<NELEM(melodic);i++)
            if(source==melodic[i])return melodic[(i+1+step%(NELEM(melodic)-1))%NELEM(melodic)];
        return melodic[step%NELEM(melodic)];
    }
    const unsigned home_engine=origin->engine;
    const uint8_t *pool=bono_travel_pool[role==0 && bono_part(k)==3?8:role];
    uint8_t order[sizeof bono_travel_pool[0]];
    int score[sizeof bono_travel_pool[0]];
    unsigned count=0;
    for(unsigned i=0;pool[i]!=255;i++){
        unsigned patch=pool[i];
        if(same_role && patch==original)continue;
        const amb_recipe_t *r=amb_recipe(role,patch);
        /* Avoid sync leads on soft keys and stacked A22 voices on an
         * outgoing polyphonic chord. Leave headroom for the old tail. */
        if(guest && (role==7 || origin->role==0) && r->engine==ENGI_AMB_A22)continue;
        /* Introduce drawbars only when the player already chose that character. */
        if(role==3 && patch==18 && home_engine!=ENGI_AMB_A22)continue;
        if(role==3 && __builtin_abs(bono_bass_body(patch)-bono_bass_body(original))>20)continue;
        if(role==2 && r->engine==ENGI_AMB_A22 && patch==18 && home_engine!=ENGI_AMB_A22)continue;
        if(r->engine==ENGI_WHEEL && home_engine!=ENGI_WHEEL)continue;
        if(role==0 && r->engine==ENGI_AMB_A22 && home_engine!=ENGI_AMB_A22)continue;
        int cost=__builtin_abs(r->attack-origin->base[P_ATK])+
                 __builtin_abs(r->color+25-origin->base[P_FCUT])+
                 __builtin_abs(r->release-origin->base[P_REL])/2;
        if(r->engine!=home_engine)cost+=18;
        if(role==4 && same_role && home_engine==ENGI_DRUM && r->engine==ENGI_DRUM){
            /* Tone and drive carry more weight than decay and noise. */
            cost=2*__builtin_abs(bono_kit_macro(patch,2)-origin->base[P_E2])
                +__builtin_abs(bono_kit_macro(patch,3)-origin->base[P_E3])
                +__builtin_abs(bono_kit_macro(patch,4)-origin->base[P_E4])
                +2*__builtin_abs(bono_kit_macro(patch,7)-origin->base[P_E7]);
            if(bono_scope()==BONO_BOTH){
                int backbeat=origin->drums[1] || (origin->generated && amb_controls.groove[k]!=BONO_GRID);
                int low=bono_drum_body_delta(0,original,patch);
                int attack=bono_drum_body_delta(2,original,patch);
                cost+=4*__builtin_abs(low)+14*__builtin_abs(attack-low);
                if(backbeat)cost+=3*__builtin_abs(bono_drum_body_delta(1,original,patch));
            }
        }
        /* This bass handoff has a measured level trim in bono_swap_voice. */
        if(same_role && role==3 && original==BONO_DUB_FELT && patch==BONO_ROUND_SUB)cost-=96;
        for(unsigned j=0;j<4;j++){
            const amb_layer_t *playing=&amb.layer[j];
            if(j==k || !playing->level || playing->base[P_MUTE] || (ensemble_stop_mask&(1u<<j)) ||
               (ambr.solo>=0 && ambr.solo!=(int)j))continue;
            const amb_layer_t *other=bono_starting_voice(j);
            if(other->role==role && other->patch==patch){cost=1000;break;}
            if(other->role!=6 && r->engine==other->engine && other->role!=4 &&
               __builtin_abs(r->color-amb_recipe(other->role,other->patch)->color)<20)
                cost+=18;
        }
        if(cost>=1000)continue;
        unsigned j=count++;
        while(j && score[j-1]>cost){score[j]=score[j-1];order[j]=order[j-1];j--;}
        score[j]=cost;order[j]=(uint8_t)patch;
    }
    if(!count)return same_role?original:pool[0];
    /* Use every candidate before repeating. Later rounds reorder the
     * interior, leaving the ends distinct across the round boundary. */
    unsigned slot=(visit-1)%count,round=(visit-1)/count;
    if(round && slot && slot+1<count){
        unsigned offset=amb_hash(amb.policy.seed+k+round*37)%(count-2);
        slot=1+(slot-1+offset)%(count-2);
    }
    /* Sustained chord changes need more room than separate struck notes. */
    if(role==0 && count>=4){
        unsigned contrast=count>=6?count-1:1;
        if(slot==1)slot=2;
        else if(slot==2)slot=contrast;
        else if(slot==contrast)slot=1;
    }
    unsigned rank=slot/2+(slot%2)*((count+1)/2);
    if(bono_scope()==BONO_BOTH){
        /* Draw a repeatable route from the opening ensemble. Nearby foreground
         * handoffs keep their two familiar voices; later visits explore the
         * others without returning to either or repeating within a round. */
        unsigned route=amb.policy.seed;
        for(unsigned j=0;j<4;j++){
            const amb_layer_t *start=bono_starting_voice(j);
            route=route*31u+start->patch+37u*start->role+bono_wire_source(amb_controls.groove[j]);
        }
        unsigned part=bono_part(k);
        route=amb_hash(route+part);
        if(part==0 && role==4){
            /* Give a new beat two related kits first, then open the rest
             * of the ranked bank. Every eligible sound is still visited. */
            rank=slot;
        }else if(part==3){
            unsigned near=count<4?count:4;
            if(rank<near)rank=(rank+route%near)%near;
        }else if(part==2 && count>=5){
            /* Ranks 0 and 1 belong to the first two chord visits. */
            if(rank>=2)rank=2+(rank-2+route%(count-2))%(count-2);
        }else if(part==1 && rank>=1 && count>2){
            rank=1+(rank-1+route%(count-1))%(count-1);
        }
    }
    if(guest && count>1 && bono_mix.last_patch[role]==order[rank]+1u)
        rank=(rank+1)%count;
    return order[rank];
}
static unsigned bono_fit_patch(unsigned k,const amb_layer_t *origin,unsigned role,unsigned visit)
{
    return bono_ranked_patch(k,origin,role,visit,0);
}
/* Integrated levels (LUFS, rounded) from the same dyads or kit strikes
 * at equal fader settings. Leave unmeasured patches at a neutral offset. */
static int bono_audition_level(unsigned role,unsigned patch)
{
    static const int8_t kits[]={-29,-30,-39,-32,-29,-33,-30,-24,-34,-26,-29};
    static const int8_t stabs[]={-25,-21,-27,-24,-22};
    if(role==4 && patch<NELEM(kits))return kits[patch];
    if(role==0){
        if(patch>=13 && patch<=17)return stabs[patch-13];
        if(patch==30 || patch==33)return -30;
        if(patch==26 || patch==27)return -39;
    }
    if(role==2){
        if(patch>=15 && patch<=20)return -36;
        if(patch==12)return -28;
        return -20;
    }
    return -25;
}
/* When a rhythm layer is present, leave its attacks audible through an
 * incoming sustained bed or a struck FM voice with a strong upper partial. */
static unsigned bono_rhythm_in_mix(unsigned k)
{
    for(unsigned j=0;j<4;j++){
        const amb_layer_t *l=&amb.layer[j];
        if(j!=k && l->role==4 && l->level && !l->base[P_MUTE] &&
           !(ensemble_stop_mask&(1u<<j)) && (ambr.solo<0 || ambr.solo==(int)j))
            return 1;
    }
    return 0;
}
static void bono_mix_sound(unsigned k,int stage)
{
    amb_layer_t *l=&amb.layer[k],*origin=&travel.origin[k];
    if(!bono_mix.colour[k]){
        *origin=*l;
        bono_mix.home_trim[k]=amb_controls.swap[k]&BONO_SUB_TRIM;
    }
    unsigned role=origin->role;
    unsigned original=role==6?origin->base[P_E0]:origin->patch;
    unsigned patch=original;
    if(stage>=4 && role!=6 && !amb_acid(origin) && (role!=4 || original || bono_scope()==BONO_BOTH))
        patch=bono_fit_patch(k,origin,role,(unsigned)stage/4);
    unsigned current=role==6?l->base[P_E0]:l->patch;
    int change=current!=patch;
    if(change && (ambr.handoff[k] || ambr.fade_slot[k])){bono_mix.retry=1;return;}
    if(change){
        amb_sound_change(k);
        bono_swap_voice(k,role,patch);
        if(role==3 && patch!=original && bono_scope()==BONO_BOTH){
            int home=bono_bass_body(original);
            if(bono_mix.home_trim[k])home+=home<=-10?8:-8;
            int body=bono_bass_body(patch);
            amb_controls.swap[k]&=~BONO_SUB_TRIM;
            if((body<=-10 && home-body>=7) || (body>-10 && body-home>=7))
                amb_controls.swap[k]|=BONO_SUB_TRIM;
        }
        if(patch==original)
            amb_controls.swap[k]=(amb_controls.swap[k]&~BONO_SUB_TRIM)|bono_mix.home_trim[k];
    }
    /* Copy only the patch parameters. Keep manual arp, inserts, notes, lock,
     * performance macros and level under the player's control throughout. */
    int mute=l->base[P_MUTE];
    if(patch==original){
        if(change){
            l->engine=origin->engine;l->patch=origin->patch;
            memcpy(l->base,origin->base,sizeof l->base);
        }else{
            l->base[P_FCUT]=origin->base[P_FCUT];l->base[P_DLY]=origin->base[P_DLY];
            if(role==4)l->base[P_LN2]=origin->base[P_LN2];
        }
    }else{
        amb_layer_t voice=*origin;
        amb_fill_patch(&voice,amb.key,k,role,patch);
        l->engine=voice.engine;l->patch=voice.patch;
        memcpy(l->base,voice.base,sizeof l->base);
        l->base[P_TRANS]=origin->base[P_TRANS];l->base[P_PAN]=origin->base[P_PAN];
        l->base[P_VOICE]=origin->base[P_VOICE];
        l->base[P_DLY]=origin->base[P_DLY];l->base[P_REV]=origin->base[P_REV];
        if(bono_scope()==BONO_BOTH && (role==4 || bono_foreground_voice(k))){
            int relative=bono_audition_level(role,original)-bono_audition_level(role,patch);
            int saved=origin->base[P_LEVEL]-amb_recipe(role,original)->level;
            l->base[P_LEVEL]=clamp(voice.base[P_LEVEL]+clamp(relative+saved,-12,12),0,127);
        }
        if(bono_scope()==BONO_BOTH && role==4 && voice.engine==ENGI_DRUM && origin->engine==ENGI_DRUM){
            /* The fader balances the whole kit. Match part of the remaining
             * kick/snare difference using the drum engine's square-law lanes. */
            static const uint8_t gain[]={91,96,102,108,114,121,128,136,144,152,161,171,181};
            int fader=(l->base[P_LEVEL]-voice.base[P_LEVEL])/2;
            for(unsigned lane=0;lane<2;lane++){
                int delta=bono_drum_body_delta(lane,original,patch);
                if(!lane){
                    int attack=bono_drum_body_delta(2,original,patch);
                    if(attack<delta)delta=attack;
                }
                int db=clamp((delta-fader)/2,-6,6);
                unsigned param=P_LN0+(lane?DV_SNARE:DV_KICK);
                l->base[param]=clamp((origin->base[param]*gain[6+db]+64)/128,0,127);
            }
        }
        if(bono_scope()==BONO_BOTH && bono_rhythm_in_mix(k)){
            if(bono_part(k)==3 && role==0){
                /* Lengthen the gaps under the kit when swapping in a slow
                 * pad. Its attack and the player's front-panel gain survive. */
                int overlap=clamp((voice.base[P_SUS]-64)/6,0,9);
                l->base[P_LEVEL]=clamp(voice.base[P_LEVEL]-7-overlap,0,127);
            }
            if(bono_foreground_voice(k) && voice.engine==ENGI_SINEFM){
                l->base[P_LEVEL]=clamp(l->base[P_LEVEL]-6,0,127);
                l->base[P_FRES]=clamp(voice.base[P_FRES]-6,0,127);
                /* A positive FM contour puts the brightest partials on the
                 * initial strike. Ease that strike into the existing beat. */
                int strike=voice.base[P_E2];
                if(strike>24)l->base[P_E2]=24+(strike-24)/3;
            }
        }
        if(role==4 || role==3){
            int cutoff=origin->base[P_FCUT];
            l->base[P_FCUT]=clamp(voice.base[P_FCUT],cutoff-8,cutoff+8);
        }
        if(bono_scope()==BONO_BOTH && bono_foreground_voice(k)){
            /* Let a bright incoming tine sit behind the snare; its softer
             * repeat fills the rest between the bass and the next stab. */
            int ceiling=clamp(origin->base[P_FCUT]-8,60,92);
            l->base[P_FCUT]=clamp(voice.base[P_FCUT],12,ceiling);
        }
        if(role!=4){
            l->base[P_ATK]=clamp(voice.base[P_ATK],origin->base[P_ATK]-8,origin->base[P_ATK]+8);
            l->base[P_REL]=clamp(voice.base[P_REL],origin->base[P_REL]-20,origin->base[P_REL]+20);
            if(role==0 && bono_scope()==BONO_BOTH && bono_part(k)==3 && bono_rhythm_in_mix(k))
                l->base[P_REL]-=clamp((l->base[P_REL]-56)/2,0,20);
        }
    }
    l->base[P_MUTE]=mute;
    if(stage<0 || stage==1 || (stage>0 && patch==original)){
        int off=stage<0?stage*13:stage==1?10:-8-clamp(stage,0,16);
        l->base[P_FCUT]=clamp(origin->base[P_FCUT]+off,8,127);
        if(role!=3)l->base[P_DLY]=clamp(origin->base[P_DLY]+(stage<0?-off:5),0,100);
        if(role==4)l->base[P_LN2]=clamp(origin->base[P_LN2]+off,0,127);
    }
    if(change && song.playing && stage && bono_scope()==BONO_BOTH &&
       (role==4 || bono_foreground_voice(k)))
        bono_mix.arrival_end[k]=ambr.step+8;
    ++amb_base_revision[k];
    if(change && !ambr.handoff[k])amb_apply_patch(k);
    bono_mix.colour[k]=stage;
}

static void bono_mix_boundary(int immediate)
{
    if(!travel.ready)return;
    int distance=travel.wanted-bono_mix.position;
    bono_mix.retry=0;
    if(distance)bono_mix.edited=0;
    bono_mix.position+=immediate?distance:clamp(distance,-1,1);
    travel.colour=clamp(bono_mix.position*4,-72,72);
    unsigned locks=amb_travel_guard(),scope=bono_scope();
    int pos=bono_mix.position;
    if(scope!=BONO_BOTH || pos<8)bono_mix.foreground=0;
    else{
        if(bono_mix.foreground && !bono_foreground_voice(bono_mix.foreground-1))
            bono_mix.foreground=0;
        /* Keep the same foreground across bars, including locks and handoff retries. */
        for(unsigned k=0;!bono_mix.foreground && k<4;k++){
            if(((locks|ensemble_stop_mask|bono_mix.edited)&(1u<<k)) ||
               amb.layer[k].base[P_MUTE] || !amb.layer[k].level)continue;
            if(bono_foreground_voice(k))bono_mix.foreground=k+1;
        }
    }
    for(unsigned k=0;k<4;k++){
        if(locks&(1u<<k))continue;
        amb_controls.groove_shift[k]=bono_shift(bono_mix.home_groove[k]+(scope==BONO_SOUNDS?0:pos));
        int stage=0;
        if(scope==BONO_SOUNDS || (scope==BONO_BOTH && pos<0))stage=bono_sound_stage(k,pos);
        else if(scope==BONO_BOTH && k+1==bono_mix.foreground)
            stage=4*(pos/8);
        else if(scope==BONO_BOTH && pos>=16){
            /* Hand the new rhythm to the kit first, then the bass, answers and bed. */
            static const uint8_t entrance[]={18,21,26,36};
            unsigned at=entrance[bono_part(k)];
            if((unsigned)pos>=at)stage=4*(1+(pos-(int)at)/16);
        }
        if(bono_mix.guest==k+1)continue;
        if(!immediate && bono_mix.previous_layer==k+1 && ambr.step-bono_mix.role_step<64)continue;
        if(stage!=bono_mix.colour[k] && !(bono_mix.edited&(1u<<k)))bono_mix_sound(k,stage);
    }
    if(!travel.wanted && !bono_mix.position){
        for(unsigned k=0;k<4;k++)
            if(bono_mix.colour[k] || amb_controls.groove_shift[k]!=bono_mix.home_groove[k])return;
        travel.ready=0;
    }
}
static void bono_mix_turn(int delta)
{
    unsigned loading=ambr.loading;ambr.loading=1;
    if(!travel.ready){
        memcpy(bono_mix.home_groove,amb_controls.groove_shift,sizeof bono_mix.home_groove);
        bono_mix.edited=0;travel.ready=1;
    }
    travel.paused=0;
    travel.wanted=clamp(travel.wanted+delta,-2,amb_endless()?999999:4);
    if(!song.playing)bono_mix_boundary(1);
    ambr.loading=loading;ambr.dirty=1;
}
static void bono_mix_scope(int delta)
{
    ambr.loading=1;
    bono_end_visit();
    unsigned scope=amb_wrap((int)bono_scope()+delta,NELEM(bono_scopes));
    amb_controls.walk[5]=(amb_controls.walk[5]&31u)|(scope<<5);
    travel.paused=0;
    if(!song.playing)bono_mix_boundary(1);
    ambr.loading=0;ambr.dirty=1;
}
/* The clock offers a change. A written pulse and its low end must survive
 * even when the player has moved those parts to other layers. */
static int bono_role_free(unsigned k)
{
    const amb_layer_t *l=&amb.layer[k];
    return l->generated && l->mode!=AMB_ARP && l->mode!=AMB_CHANT &&
           amb_controls.groove[k]!=BONO_GRID && l->role!=3 && l->role!=4 &&
           l->role!=6 && !amb_acid(l) && bono_part(k)>=2;
}

static void amb_change_role(void)
{
    if(ambr.solo>=0 || calm.active || recall_bar)return;
    if(bono_mix.previous_layer && ambr.step-bono_mix.role_step<64)return;
    unsigned blocked=amb_travel_guard() | role_pending | ensemble_stop_mask;
    unsigned attacks=0,roles=0,foundations=0;
    for(unsigned k=0;k<4;k++){
        const amb_layer_t *l=&amb.layer[k];
        if(!l->level || l->base[P_MUTE] || (ensemble_stop_mask&(1u<<k))){
            blocked|=1u<<k;
            continue;
        }
        if(ambr.handoff[k] || ambr.fade_slot[k])return;
        foundations+=l->role<2;
        roles|=1u<<l->role;
        attacks+=bono_mix.attacks[k];
    }
    unsigned dice=amb_hash(amb.policy.seed+lane_clock[1].serial);
    unsigned seat=0,role=0;
    int best=0;
    if(bono_mix.guest){
        seat=bono_mix.guest-1;
        if(!bono_role_free(seat)){bono_end_visit();return;}
        if(blocked&(1u<<seat))return;
    }else{
        int space=travel.wanted<bono_mix.position || travel.wanted<0;
        for(unsigned k=0;k<4;k++){
            if((blocked&(1u<<k)) || !bono_role_free(k))continue;
            int bed=bono_part(k)==3;
            unsigned current=amb.layer[k].role;
            /* Sustained and struck parts can share a Pad but play different jobs. */
            unsigned options=bed?3u:((1u<<0)|(1u<<2)|(1u<<7));
            if(current<2 && !bed && foundations<2)continue;
            options&=~(1u<<current);
            for(unsigned r=0;r<8;r++){
                if(!(options&(1u<<r)))continue;
                int score=1+(int)(amb_hash(dice+17*k+r)%6);
                if(bed==space)score+=4;
                if(bono_mix.previous_layer==k+1)score-=4;
                if(bono_mix.previous_role==r && bono_mix.previous_layer)score-=3;
                if(roles&(1u<<r))score-=3;
                if(r==7 && (attacks>13 || space || bono_mix.attacks[k]>3))score-=7;
                if(r==2 && attacks>10)score+=3;
                if(score>best){best=score;seat=k;role=r;}
            }
        }
        if(!best)return;
    }
    amb_layer_t *l=&amb.layer[seat];
    unsigned before=l->role;
    /* Keep the player's mix, modulation and sequence on the layer. Only
     * the oscillator, envelope and voicing visit, even with a long tail. */
    amb_layer_t next;
    if(bono_mix.guest){
        bono_new_sound(seat);
        next=bono_mix.return_voice;
        bono_mix.colour[seat]=bono_mix.return_colour;
    }else{
        unsigned patch=bono_ranked_patch(seat,l,role,1+((dice>>8)&1u),1);
        bono_mix.last_patch[role]=patch+1;
        bono_mix.return_colour=bono_mix.colour[seat];
        bono_mix.return_voice=*l;
        next=*l;
        amb_fill_patch(&next,amb.key,seat,role,patch);
        next.base[P_PAN]=l->base[P_PAN];
        next.base[P_TRANS]=l->base[P_TRANS];
        next.base[P_DLY]=l->base[P_DLY];
        next.base[P_REV]=l->base[P_REV];
        next.base[P_VOICE]=l->base[P_VOICE];
        if(bono_part(seat)==2){
            int balance=bono_audition_level(before,l->patch)-bono_audition_level(role,patch);
            next.base[P_LEVEL]=clamp(next.base[P_LEVEL]+clamp(balance,-10,6)-(role==7?9:4),0,127);
            next.base[P_REL]=clamp(next.base[P_REL],25,62);
            next.base[P_FCUT]=clamp(next.base[P_FCUT],24,clamp(l->base[P_FCUT],55,82));
            if(next.engine==ENGI_SINEFM && next.base[P_E2]>24)
                next.base[P_E2]=24+(next.base[P_E2]-24)/3;
        }
        bono_new_sound(seat);
        bono_mix.guest=seat+1;
        bono_mix.previous_role=role;
    }
    amb_sound_change(seat);
    bono_swap_voice(seat,next.role,next.patch);
    l->role=next.role;l->engine=next.engine;l->patch=next.patch;
    memcpy(l->base,next.base,sizeof l->base);
    if(!ambr.handoff[seat])amb_apply_patch(seat);
    bono_mix.role_step=ambr.step;
    bono_mix.previous_layer=seat+1;
    bono_mix.arrival_end[seat]=ambr.step+8;
    ambr.recent_valid[seat]=0;
    amb_auto_event(AUTO_ROLE,seat,before,l->role);
}
