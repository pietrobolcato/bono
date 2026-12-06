/* SPDX-License-Identifier: GPL-3.0-only */
/* A trip starts from the player's own four layers. Song saves capture the
 * audible patches and groove offsets, and become a fresh zero on recall. */
static const char *const bono_scopes[]={"Both","Groove","Sounds"};
static struct {
    int position;
    int8_t home_groove[4],colour[4];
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
{bono_mix.colour[k]=0;if(travel.ready)bono_mix.edited|=1u<<k;}

static int bono_shift(int value)
{
    /* A clockwise circuit visits each of the four phrase banks. */
    return value<0?clamp(value,-2,0):value%16;
}
static unsigned bono_role_part(unsigned role)
{return role==4?0:role==3?1:role==1 || role==5?3:2;}
static unsigned bono_part(unsigned k)
{
    unsigned source=amb_controls.groove[k];
    if(amb.layer[k].generated && source && source<BONO_GRID)return (source-1)%4;
    const amb_layer_t *l=&amb.layer[k];
    if(l->role==0 && bono_bed_patch(l->patch))return 3;
    return bono_role_part(l->role);
}
static int bono_sound_stage(unsigned k,int position)
{
    unsigned part=bono_part(k);
    if(position<0)return position==-1 && part==1?0:position;
    unsigned bank=(unsigned)position/4,within=position%4;
    if(part==0 && within && !bank)return within==1?1:4;
    unsigned threshold=part==0?2:part==1?3:4;
    return (int)((bank+(within>=threshold))%4)*4;
}
static int bono_foreground_voice(unsigned k)
{
    const amb_layer_t *l=&amb.layer[k];
    return (l->role==0 || l->role==2 || l->role==7) && !amb_acid(l) && bono_part(k)==2;
}
static void bono_mix_sound(unsigned k,int stage)
{
    amb_layer_t *l=&amb.layer[k],*origin=&travel.origin[k];
    if(!bono_mix.colour[k]){
        *origin=*l;
        bono_mix.home_trim[k]=amb_controls.swap[k]&BONO_SUB_TRIM;
    }
    unsigned part=bono_part(k),role=origin->role;
    unsigned original=role==6?origin->base[P_E0]:origin->patch;
    unsigned patch=original;
    unsigned family=stage>0?(unsigned)stage/4:0;
    if(family && role!=6 && !amb_acid(origin)){
        /* Keep the playing role, pitch register and written grid intact. */
        unsigned seat=role==0 && original>=BONO_DUB_CHORD?
            (original==BONO_LOWPASS_STRINGS?3:2):part;
        if(role==0 || role==3 || role==4 || role==2){
            patch=bono_next_patch(role,seat,original,family);
        }else{
            unsigned source=amb_controls.groove[k],bank=0;
            if(source && source<BONO_GRID)bank=(source-1)/4;
            else for(unsigned i=0;i<4;i++)if(bono_voices[i][part].role==role &&
                     bono_voices[i][part].patch==original){bank=i;break;}
            const struct bono_voice *v=&bono_voices[(bank+family)%4][part];
            patch=v->role==role?v->patch:original;
            if(patch==original)patch=amb_stage_sound(k,role,(int)family,original);
        }
        if((role==4 && original==0) || (role==3 && patch==11) ||
           (role==7 && patch==1))patch=original;
    }
    unsigned current=role==6?l->base[P_E0]:l->patch;
    int change=current!=patch;
    if(change && (ambr.handoff[k] || ambr.fade_slot[k])){bono_mix.retry=1;return;}
    if(change){
        amb_sound_change(k);
        bono_swap_voice(k,role,patch);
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
    }
    l->base[P_MUTE]=mute;
    if(stage<0 || stage==1 || (stage>0 && patch==original)){
        int off=stage<0?stage*13:stage==1?10:-8-stage;
        l->base[P_FCUT]=clamp(origin->base[P_FCUT]+off,8,127);
        if(role!=3)l->base[P_DLY]=clamp(origin->base[P_DLY]+(stage<0?-off:5),0,100);
        if(role==4)l->base[P_LN2]=clamp(origin->base[P_LN2]+off,0,127);
    }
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
            stage=4*(1+(pos/8)%4);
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
    unsigned scope=amb_wrap((int)bono_scope()+delta,NELEM(bono_scopes));
    amb_controls.walk[5]=(amb_controls.walk[5]&31u)|(scope<<5);
    travel.paused=0;
    if(!song.playing)bono_mix_boundary(1);
    ambr.loading=0;ambr.dirty=1;
}
