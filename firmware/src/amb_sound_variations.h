/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMB_SOUND_VARIATIONS_H
#define AMB_SOUND_VARIATIONS_H
/* Each row is a patch's performance menu. Articulations are shared where
 * they make musical sense. They are voiced from that patch's own engine
 * program and envelope, so an electric tine and a brass oscillator respond
 * to the same performance direction through different synthesis controls. */
enum {
    V_ORIGINAL,V_VEIL,V_BLOOM,V_CLOSE,V_REED,V_CHIME,V_VELVET,V_DUB,
    V_PEDAL,V_PLUCK,V_BRASS,V_SLIDE,V_BRUSH,V_FLOOR,V_SPARK,V_WASH,V_RADIO,V_DOWNPOUR,V_STORM,
    V_STILL_WATER,V_TWIN_REEDS,V_GLASS_TIDE,V_HALO,V_LANTERN
};
static const struct {
    const char *name;
    int8_t attack,release,tone,body,space,echo;
} amb_voicing[]={
    {"Original",0,0,0,0,0,0},
    {"Veil",18,6,-39,-19,6,-23},
    {"Slow bloom",16,22,6,14,28,7},
    {"Close mic",-38,-24,12,-13,-65,-52},
    {"Reed edge",-29,-13,15,38,-31,-21},
    {"Silver tine",-23,4,33,29,-8,-19},
    {"Felt",-7,-36,-41,-26,-36,-33},
    {"Dub send",-32,-24,-12,9,-21,48},
    {"Low pedal",-12,17,-42,-16,-40,-31},
    {"Palm mute",-45,-42,-21,-33,-54,-45},
    {"Open brass",-27,3,34,21,-18,-18},
    {"Liquid acid",-5,-17,12,29,-23,32},
    {"Brushwork",-12,-20,-30,-19,-42,-26},
    {"Floor tom",-11,18,-28,32,15,-26},
    {"Pinpoints",-29,-33,31,-26,-34,-15},
    {"Far bank",10,16,-34,-14,33,9},
    {"Intercom",-23,-12,23,21,-43,-40},
    {"Steady Downpour",0,0,0,0,0,0},{"Rain & Thunder",0,0,0,0,0,0},
    {"Still Water",0,0,0,0,0,0},{"Twin Reeds",0,0,0,0,0,0},{"Glass Tide",0,0,0,0,0,0},
    {"Octave halo",5,24,13,9,30,12},{"Lantern pulse",-18,-10,7,14,-12,-16}
};
typedef uint8_t amb_voicing_menu_t[3];
/* Patch order follows amb_palette.h; SAMPLE uses the persisted source ID. */
static const amb_voicing_menu_t amb_pad_voicings[]={
    {V_STILL_WATER,V_TWIN_REEDS,V_GLASS_TIDE},{V_BLOOM,V_REED},{V_CHIME,V_LANTERN},{V_CHIME,V_BLOOM},
    {V_HALO,V_LANTERN},{V_HALO,V_LANTERN},{V_REED,V_PLUCK},{V_HALO,V_LANTERN},
    {V_REED,V_WASH},{V_CLOSE,V_BLOOM},{V_HALO},{V_CLOSE,V_BRASS},
    {V_CLOSE},{V_BRASS,V_VEIL},{V_CHIME,V_PLUCK},{V_PLUCK,V_BLOOM},
    {V_LANTERN},{V_CLOSE,V_DUB},{V_CHIME,V_BLOOM},{V_HALO,V_LANTERN},
    {V_CLOSE,V_WASH},{V_DUB,V_WASH},{V_HALO,V_LANTERN},{V_REED,V_WASH},
    {V_HALO,V_LANTERN},{V_VEIL,V_BRASS},{V_CHIME,V_WASH},{V_PLUCK,V_WASH},
    {V_DUB},{V_BLOOM},{V_DUB,V_VELVET},{V_CLOSE,V_DUB},{V_VEIL,V_DUB},{V_VELVET,V_CHIME},{V_BLOOM,V_VEIL},
    {V_VEIL,V_WASH},{V_BRASS,V_DUB},{V_CLOSE,V_HALO},{V_PLUCK,V_DUB},
    {V_CLOSE,V_WASH},{V_VEIL,V_HALO}
};
static const amb_voicing_menu_t amb_drone_voicings[]={
    {V_BRASS},{V_HALO,V_LANTERN},{V_REED},{V_REED},
    {V_HALO,V_LANTERN},{V_HALO,V_VEIL},{V_REED,V_HALO},{V_HALO,V_LANTERN},
    {V_HALO,V_LANTERN},{V_CLOSE,V_WASH},{V_WASH,V_BLOOM},{V_HALO,V_LANTERN},
    {V_LANTERN},{V_HALO}
};
static const amb_voicing_menu_t amb_bell_voicings[]={
    {V_VELVET,V_CHIME},{V_HALO,V_LANTERN},{V_CLOSE},{V_SPARK,V_BLOOM},
    {V_HALO,V_CHIME},{V_PLUCK},{V_PLUCK,V_BLOOM},{V_HALO,V_CHIME},
    {V_CHIME,V_VELVET},{V_BLOOM},{V_BLOOM},{V_BLOOM,V_CHIME,V_LANTERN},
    {V_CHIME,V_WASH},{V_HALO,V_LANTERN},{V_DUB,V_SPARK},{V_HALO,V_SPARK},
    {V_HALO},{V_HALO},{V_HALO},{V_HALO},
    {V_HALO,V_CLOSE}
};
static const amb_voicing_menu_t amb_bass_voicings[]={
    {V_HALO,V_LANTERN},{V_HALO,V_LANTERN},{V_HALO,V_LANTERN},{V_HALO},
    {V_PEDAL,V_PLUCK},{V_HALO},{V_HALO},{V_PEDAL,V_BRASS},
    {V_REED,V_PLUCK},{V_HALO,V_LANTERN},{V_PLUCK,V_REED},{V_CLOSE,V_SLIDE,V_PEDAL},
    {V_VELVET,V_BRASS},{V_LANTERN,V_HALO},{V_HALO,V_LANTERN},{V_DUB,V_HALO},
    {V_PEDAL,V_CHIME},{V_REED,V_PEDAL},{V_HALO,V_LANTERN},{V_HALO,V_LANTERN},{V_PLUCK,V_PEDAL},{V_VELVET,V_REED}
};
static const amb_voicing_menu_t amb_drum_voicings[]={
    {V_HALO,V_LANTERN},{V_HALO,V_LANTERN},{V_HALO,V_LANTERN},{V_SPARK,V_DUB},
    {V_FLOOR,V_WASH},{V_FLOOR,V_LANTERN},{V_HALO},{V_SPARK,V_WASH},
    {V_HALO},{V_FLOOR,V_DUB},{V_BRUSH,V_SPARK}
};
static const amb_voicing_menu_t amb_sample_voicings[]={
    {V_CHIME,V_DUB},{V_HALO},{V_CLOSE,V_HALO},{V_HALO,V_LANTERN},
    {V_BLOOM,V_CLOSE},{V_BLOOM,V_DUB},{V_LANTERN},{V_BRUSH,V_WASH},
    {V_HALO,V_LANTERN},{V_HALO},{V_HALO},{V_RADIO,V_DUB},
    {V_HALO,V_CLOSE},{V_HALO},{V_BLOOM,V_LANTERN},{V_LANTERN,V_RADIO},
    {V_DUB,V_RADIO},{V_HALO},{V_HALO,V_DUB},{V_DUB},{V_BLOOM}
};
static const amb_voicing_menu_t amb_lead_voicings[]={
    {V_REED,V_CHIME},{V_WASH},{V_REED,V_BRASS},{V_CLOSE,V_WASH},
    {V_HALO,V_LANTERN},{V_HALO,V_LANTERN},{V_CLOSE,V_BLOOM},{V_HALO,V_LANTERN},
    {V_CHIME,V_WASH},{V_BRASS,V_DUB},{V_CHIME},{V_HALO,V_LANTERN}
};
static const amb_voicing_menu_t amb_texture_voicings[]={
    {V_SPARK,V_WASH},{V_SPARK,V_HALO},{V_SPARK,V_RADIO},{V_SPARK},
    {V_PLUCK},{V_SPARK,V_WASH},{V_SPARK,V_WASH},{V_PLUCK,V_WASH},
    {V_SPARK,V_HALO},{V_SPARK,V_WASH},{V_RADIO,V_SPARK},{V_SPARK,V_WASH},
    {V_DUB,V_WASH},{V_DUB,V_HALO},{V_SPARK,V_WASH},{V_DUB,V_HALO},
    {V_DUB},{V_SPARK},{V_HALO,V_LANTERN},{V_BRUSH,V_DUB},
    {V_DUB,V_SPARK},{V_DUB,V_HALO},{V_RADIO,V_WASH},{V_HALO},
    {V_SPARK},{V_CLOSE,V_WASH},{V_HALO,V_LANTERN},{V_WASH,V_SPARK},
    {V_CLOSE,V_WASH},{V_RADIO,V_LANTERN},{V_DOWNPOUR,V_STORM},{V_STORM}
};
#define AMB_CHECK_MENU(role) _Static_assert(NELEM(amb_##role##_voicings)==NELEM(amb_##role##_patches), "Every patch has a voicing menu")
AMB_CHECK_MENU(pad);AMB_CHECK_MENU(drone);_Static_assert(NELEM(amb_bell_voicings)==NELEM(amb_bells_patches),"Bells menus");
AMB_CHECK_MENU(bass);AMB_CHECK_MENU(lead);AMB_CHECK_MENU(texture);
_Static_assert(NELEM(amb_drum_voicings)==NELEM(amb_drums_patches),"Drum menus");
_Static_assert(NELEM(amb_sample_voicings)==NELEM(N_AS_SOURCE),"Sample menus");
#undef AMB_CHECK_MENU
static const uint8_t *amb_variation_menu(const amb_layer_t *l)
{
    static const amb_voicing_menu_t *const menus[]={
        amb_pad_voicings,amb_drone_voicings,amb_bell_voicings,amb_bass_voicings,
        amb_drum_voicings,amb_texture_voicings,amb_sample_voicings,amb_lead_voicings
    };
    return menus[l->role][l->role==6?l->base[P_E0]:l->patch];
}
static unsigned amb_variation_count(const amb_layer_t *l)
{
    const uint8_t *menu=amb_variation_menu(l);
    return menu[2]?4:menu[1]?3:menu[0]?2:1;
}
static unsigned amb_variation_id(const amb_layer_t *l,unsigned index)
{
    return index && index<amb_variation_count(l)?amb_variation_menu(l)[index-1]:V_ORIGINAL;
}
static const char *amb_variation_name(const amb_layer_t *l,unsigned index)
{return l->role==5 && (l->patch==30 || l->patch==31) && !index?"Chill Rain":amb_voicing[amb_variation_id(l,index)].name;}
static void amb_voice_offset(amb_layer_t *l,const amb_layer_t *original,unsigned id,int delta)
{
    const param_desc_t *d=amb_param_desc(l,id);
    l->base[id]=clamp(original->base[id]+delta,d->min,d->max);
}
static void amb_apply_variation(unsigned k,unsigned index)
{
    amb_layer_t *l=&amb.layer[k];
    if(index>=amb_variation_count(l))return;
    const unsigned id=amb_variation_id(l,index);
    if(l->role==5 && (l->patch==30 || l->patch==31)){
        if(l->patch==31){
            l->base[P_E6]=index?106:0;
            return;
        }
        l->base[P_E1]=index==1?66:index==2?35:20;
        l->base[P_E5]=index==1?102:index==2?54:16;
        l->base[P_E6]=index==2?112:0;
        l->base[P_E7]=index==1?49:index==2?71:100;
        l->base[P_FCUT]=index==1?106:index==2?108:110;
        return;
    }
    const int tone=amb_voicing[id].tone,body=amb_voicing[id].body;
    amb_layer_t original={0};
    amb_fill_patch(&original,amb.key,k,l->role,l->patch);
    if(l->role==0 && l->patch==0){
        /* Voices auditioned on the same chord, envelope and gain. */
        static const uint8_t oscillator[][8]={
            /* wave, detune, mix, noise, cutoff, resonance, drive, interval */
            {3,0,0,0,82,12,0,0},
            {2,8,62,0,82,12,0,0},
            {3,5,29,0,97,12,0,19}
        };
        for(unsigned j=0;j<8;j++)
            l->base[P_E0+j]=index?oscillator[index-1][j]:original.base[P_E0+j];
        l->base[P_DRIFT]=index?0:original.base[P_DRIFT];
        l->base[P_MORPH]=index?0:original.base[P_MORPH];
        /* Use an untouched LFO 2 for Glass Tide's slow upper fifth. A stored
         * tag distinguishes the factory route from a player's identical edit. */
        amb_lfo_settings_t *second=&amb_controls.second[k];
        static const amb_lfo_settings_t idle={0};
        const amb_lfo_settings_t tide={.rate=21,.depth=30,.dest=amb_param_route(P_E2),.pad=1};
        if(index==3 && !memcmp(second,&idle,sizeof idle))*second=tide;
        if(index!=3 && !memcmp(second,&tide,sizeof tide))*second=idle;
    }
    if(amb_legacy_glass(l)){
        original.engine=l->engine;
        const preset_t *legacy=&ENGINES[l->engine]->presets[amb_patch_preset(l)];
        for(unsigned j=0;j<8;j++)original.base[P_E0+j]=legacy->e[j];
    }
    /* Only write fields this menu voices. Keep custom source, sample trim,
     * gain, notes, macros, modulation routes and the layer insert chain. */
    unsigned colour=P_FCUT,shape=P_FRES;
    int colour_change=tone,shape_change=body;
    switch(l->engine){
    case ENGI_ANALOG: colour=P_E4;shape=P_E5;colour_change=tone<0?tone/2:tone;break;
    case ENGI_PHASE: colour=P_E2;shape=P_E3;break;
    case ENGI_FM6: colour=P_E2;shape=P_E4;colour_change=tone/2;shape_change=body/2;break;
    case ENGI_SINEFM: colour=P_E1;shape=P_E2;break;
    case ENGI_VOICE: colour=P_E4;shape=P_E5;break;
    case ENGI_WHEEL: colour=P_E3;shape=P_E5;colour_change=tone/9;break;
    case ENGI_NOISE: colour=P_E1;shape=P_E2;break;
    case ENGI_DRUM:
    case ENGI_SOFTPULSE: colour=P_E2;shape=P_E3;break;
    case ENGI_LOFI: colour=P_FCUT;shape=P_DIST;shape_change=body/2;break;
    case ENGI_AMB_SAMPLE: colour=P_E7;shape=P_FCUT;break;
    case ENGI_AMB_A22:
        if(l->base[P_E0]<8){colour=P_E2;shape=P_E1;}
        else {colour=P_E3;shape=P_E4;}
        break;
    }
    if(l->role!=0 || l->patch!=0){
        /* Sustain colour and articulation live on different controls. A slow
         * attack alone cannot turn an oscillator into a different timbre. */
        unsigned motion=P_CHOR,edge=P_ED_FLT;
        int movement=amb_voicing[id].space,detail=tone;
        /* Short, dry articulations leave a gap before the next note. A held
         * wash keeps its core after the attack, including on quieter banks. */
        int short_note=id==V_PLUCK || id==V_SPARK || id==V_CLOSE;
        int held=id==V_WASH || id==V_BLOOM || id==V_PEDAL;
        amb_voice_offset(l,&original,P_DEC,short_note?-33:held?26:0);
        amb_voice_offset(l,&original,P_SUS,short_note?-55:held?32:0);
        switch(l->engine){
        case ENGI_ANALOG:
            motion=P_E2;edge=P_E7;
            if(!amb_acid(l)){
                int wave=original.base[P_E0];
                if(id==V_VEIL || id==V_VELVET)wave=2;
                if(id==V_BLOOM || id==V_PEDAL)wave=3;
                if(id==V_REED || id==V_CHIME)wave=4;
                l->base[P_E0]=wave;
            }
            detail=id==V_CHIME?12:id==V_BLOOM || id==V_WASH?7:id==V_PEDAL?-12:0;
            movement=id==V_PEDAL?34:detail?42:body;
            break;
        case ENGI_PHASE:
            motion=P_E4;edge=P_E1;
            movement=id==V_REED || id==V_BLOOM?24:body/2;
            detail=id==V_REED?3-original.base[P_E1]:id==V_CLOSE?-original.base[P_E1]:tone/13;
            break;
        case ENGI_FM6: motion=P_E6;edge=P_E3;detail=tone/12;break;
        case ENGI_SINEFM:
            motion=P_E5;edge=P_E3;movement=tone;detail=body;
            l->base[P_E0]=id==V_CHIME || id==V_SPARK?3:held?1:short_note?0:original.base[P_E0];
            break;
        case ENGI_VOICE:
            motion=P_E2;edge=P_E3;
            movement=id==V_BLOOM || id==V_WASH?58:id==V_REED?-32:body;
            detail=tone/5;colour_change=tone/2;shape_change=body/2;
            break;
        case ENGI_WHEEL:
            motion=P_E2;edge=P_E4;movement=tone/14;detail=body/8;
            l->base[P_E0]=id==V_WASH?2:id==V_PEDAL?4:id==V_REED?6:original.base[P_E0];
            break;
        case ENGI_DRUM:
        case ENGI_SOFTPULSE:
            motion=P_E4;edge=P_E1;
            movement=id==V_BRUSH?54:id==V_FLOOR?-41:tone;
            detail=id==V_FLOOR?-35:id==V_SPARK?28:body/2;
            break;
        case ENGI_AMB_A22:
            if(l->base[P_E0]<8){motion=P_E3;edge=P_E4;detail=-tone;colour_change=tone/2;}
            else{motion=P_E1;edge=P_E2;movement=body;detail=tone;}
            break;
        case ENGI_AMB_SAMPLE:
            /* Keep source ID and trim. Loop articulation and recorded pitch
             * are audible on short hits as well as on held strings. */
            motion=P_E3;edge=P_E2;
            movement=id==V_WASH?2-original.base[P_E3]:id==V_BLOOM?3-original.base[P_E3]:
                id==V_PLUCK || id==V_CLOSE?-original.base[P_E3]:0;
            detail=id==V_PEDAL || id==V_WASH || id==V_DUB?-12:id==V_SPARK?12:0;
            if(id==V_WASH || id==V_BLOOM)l->base[P_E1]=2;
            else l->base[P_E1]=original.base[P_E1];
            break;
        case ENGI_NOISE: motion=P_E5;edge=P_E6;movement=body;detail=-tone;break;
        }
        amb_voice_offset(l,&original,motion,movement);
        amb_voice_offset(l,&original,edge,detail);
        amb_voice_offset(l,&original,colour,colour_change);
        amb_voice_offset(l,&original,shape,shape_change);
    }
    amb_voice_offset(l,&original,P_ATK,amb_voicing[id].attack);
    amb_voice_offset(l,&original,P_REL,amb_voicing[id].release);
    amb_voice_offset(l,&original,P_REV,amb_voicing[id].space);
    amb_voice_offset(l,&original,P_DLY,amb_voicing[id].echo);
    /* A field take changes perspective markedly when the tape runs slower.
     * Keep the recording, loop and owner's trim points intact. */
    if(l->role==5 && (l->patch==22 || l->patch==23 || l->patch>=28)){
        int speed=id==V_RADIO?4:id==V_CLOSE?-5:0;
        if(l->patch>=28 && (id==V_DUB || id==V_WASH))speed=-9;
        if(l->patch==28 && id==V_CLOSE)speed=4;
        amb_voice_offset(l,&original,P_E2,speed);
    }
    const uint8_t *menu=amb_variation_menu(l);
    if(menu[0]>=V_HALO || menu[1]>=V_HALO || menu[2]>=V_HALO){
        /* Keep octave shifts in key; a held lantern cycles the amp envelope.
         * One-shot percussion instead picks out the high or middle band. */
        int halo=id==V_HALO,pulse=id==V_LANTERN;
        l->base[P_TRANS]=halo?clamp(original.base[P_TRANS]+12,-24,24):original.base[P_TRANS];
        l->base[P_ELOOP]=pulse?1:original.base[P_ELOOP];
        if(pulse){l->base[P_ATK]=21;l->base[P_DEC]=33;l->base[P_SUS]=28;}
        if(l->role==4){
            l->base[P_FTYPE]=halo?1:pulse?2:original.base[P_FTYPE];
            l->base[P_FCUT]=halo?48:pulse?62:original.base[P_FCUT];
            l->base[P_FRES]=halo || pulse?29:original.base[P_FRES];
        }
    }
    if(amb_acid(l) || (l->engine==ENGI_AMB_A22 && l->base[P_E0]==13)){
        int liquid=id==V_SLIDE,shortened=id==V_PLUCK;
        amb_voice_offset(l,&original,P_GLIDE,liquid?22:shortened?-48:0);
        amb_voice_offset(l,&original,P_DEC,liquid?11:shortened?-29:0);
        if(amb_acid(l))amb_voice_offset(l,&original,P_ED_FLT,liquid?4:shortened?-21:0);
    }
}
#endif
