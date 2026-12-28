/* SPDX-License-Identifier: GPL-3.0-only */
/* Browser order is independent of the stable patch IDs stored in a song. */
static const uint8_t *bono_browser_order(unsigned role)
{
    static const uint8_t pad[]={30,31,32,33,18,34,BONO_BLUE,BONO_OCHRE,BONO_MOON,BONO_IDEA,BONO_MEZZO,BONO_ARIA,13,0,1,2,3,4,5,6,7,8,9,10,11,12,14,15,16,17,19,20,21,22,23,24,25,26,27,28,29};
    static const uint8_t bass[]={0,20,21,12,19,14,11,1,2,3,4,5,6,7,8,9,10,13,15,16,17,18};
    static const uint8_t lead[]={0,1,7,2,3,4,5,6,8,9,10,11};
    static const uint8_t kit[]={BONO_CELLAR_KIT,BONO_GHOST_KIT,0,BONO_SPARSE_TICKS,1,3,6,2,4,5,8};
    _Static_assert(NELEM(pad)==NELEM(amb_pad_patches) && NELEM(bass)==NELEM(amb_bass_patches) &&
                   NELEM(kit)==NELEM(amb_drums_patches) && NELEM(lead)==NELEM(amb_lead_patches),"Every patch has a browser position");
    return role==0?pad:role==3?bass:role==4?kit:role==7?lead:0;
}
static int bono_bed_patch(unsigned patch)
{
    return patch==18 || patch==BONO_LOWPASS_STRINGS || patch==4 || patch==2 ||
        (patch>=BONO_BLUE && patch<=BONO_ARIA && patch!=BONO_IDEA);
}
/* Auditioned roles. A pad playing stabs and one holding a bed draw from
 * different lists. Entries are stable patch IDs, independent of browser order. */
static const uint8_t bono_travel_pool[][12]={
    {BONO_DUB_CHORD,BONO_TAPE_CHORD,BONO_WIRE_TINE,13,14,17,15,16,26,27,BONO_HOLLOW_ORGAN,255},
    {0,1,3,4,5,7,10,12,2,255},                    /* drones */
    {15,16,17,18,19,20,12,0,4,8,255},             /* pitched keys and bells */
    {0,BONO_WOOD_SUB,BONO_DUB_FELT,14,BONO_SLOW_REESE,15,1,18,255},
    {BONO_CELLAR_KIT,BONO_GHOST_KIT,1,3,6,2,5,BONO_SPARSE_TICKS,255},
    {0,1,3,4,6,7,8,10,11,255},                    /* environmental textures */
    {255},                                          /* keep recorded samples */
    {0,2,5,4,7,8,9,11,3,255},                     /* leads */
    {18,BONO_LOWPASS_STRINGS,4,2,0,5,6,14,16,255} /* sustained pad part */
};
/* The kit's own lane synthesis, the organ drawbars and each oscillator table
 * use different units. Store these as the engine actually reads them. */
static const int8_t bono_tuned_kits[][8]={{48,56,47,55,48,5,0,8},{75,72,83,39,80,11,2,9}};
static int bono_kit_macro(unsigned patch,unsigned param)
{
    if(patch==BONO_CELLAR_KIT || patch==BONO_GHOST_KIT)return bono_tuned_kits[patch-BONO_CELLAR_KIT][param];
    const amb_recipe_t *r=amb_recipe(4,patch);
    if(r->engine==ENGI_DRUM){
        if(param==2)return r->color;
        if(param==3)return 38+patch*4;
        if(param==7)return 0;
    }
    return ENGINES[r->engine]->presets[r->preset].e[param];
}
/* Tono Solar and Dream settings. Requires the Velvet Saw template (role 0,
 * patch 2) on an ANALOG track. Keep the song's key and pattern. */
static const struct solar_settings {
    uint8_t wave,cents,mix,cut,res,attack,decay,sustain,release,glide;
    uint8_t chorus,reverb,delay;
    int8_t pan;
    uint8_t rate,depth,dest,rate2,depth2,dest2;
} solar_bank[]={
    {2,15,57,99,40,45,56,127,103,6,73,91,66,-22,73,13,1,20,24,3}, /* The Blue Hour L4 */
    {0,12,52,66,40,26,56,127,55,43,55,47,10,-33,15,21,0,0,0,0}, /* Ochre L2 */
    {7,13,57,98,51,45,56,127,76,43,45,58,18,16,19,29,0,18,36,2}, /* Moon L3 */
    {3,7,39,100,40,4,33,15,23,0,26,48,30,21,26,22,0,0,0,0}, /* A Little Idea L3 */
};
static amb_lfo_settings_t solar_motion(unsigned patch)
{
    const struct solar_settings *v=solar_bank+(patch-BONO_BLUE);
    return (amb_lfo_settings_t){.rate=v->rate2,.depth=v->depth2,.dest=v->dest2};
}
static void solar_voice(amb_layer_t *l)
{
    const struct solar_settings *v=solar_bank+(l->patch-BONO_BLUE);
    int16_t *p=l->base;
    p[P_E0]=v->wave;p[P_E1]=v->cents;p[P_E2]=v->mix;p[P_E3]=0;
    p[P_E4]=v->cut;p[P_E5]=v->res;p[P_E6]=8;p[P_E7]=0;
    p[P_FCUT]=120;p[P_FRES]=p[P_ED_FLT]=p[P_DRIFT]=0;
    p[P_ATK]=v->attack;p[P_DEC]=v->decay;p[P_SUS]=v->sustain;p[P_REL]=v->release;
    p[P_VOICE]=V_MONO;p[P_GLMODE]=1;p[P_GLIDE]=v->glide;
    p[P_CHOR]=v->chorus;p[P_REV]=v->reverb;p[P_DLY]=v->delay;p[P_PAN]=v->pan;
    p[P_LRATE]=v->rate;p[P_LPHASE]=0;
    l->lfo_dest=v->dest;l->lfo_depth=v->depth;
}

static int bono_opera(const amb_layer_t *l)
{
    return l->engine==ENGI_VOICE && !l->role && (l->patch==BONO_MEZZO || l->patch==BONO_ARIA);
}
static int bono_solar(const amb_layer_t *l)
{
    return !l->role && l->patch>=BONO_BLUE && l->patch<=BONO_IDEA;
}
static void bono_voice_patch(amb_layer_t *l)
{
    static const struct {
        int8_t engine[8];
        uint8_t decay,sustain,attack,release,cutoff,resonance,chorus;
        int8_t filter_env;
    } voices[]={
        {{1,4,44,0,43,38,14,0},46,49,1,31,84,18,0,29},    /* muted square chord */
        {{2,-8,3,5,5,42,17,0},58,110,2,43,113,7,0,0},    /* hollow, percussive organ */
        {{0,19,65,17,67,31,42,0},64,80,6,53,90,21,13,13}, /* beating, dusty saws */
        {{3,6,70,54,0,13,0,5},52,36,3,48,105,0,0,0},      /* struck FM tine */
        {{0,10,38,4,75,16,2,12},84,110,64,94,95,9,25,8},  /* slow filtered strings */
        {{1,4,57,39,0,32,4,0},37,26,1,18,118,0,0,0},      /* short woody FM sub */
        {{0,15,63,0,47,15,11,0},90,107,7,36,83,14,0,8}    /* detuned low saws */
    };
    unsigned patch=l->patch;
    if(bono_solar(l)){solar_voice(l);return;}
    if(bono_opera(l)){
        l->base[P_VOICE]=V_MONO;l->base[P_CHOR]=0;l->base[P_LRATE]=15;
        l->base[P_SUS]=112;l->base[P_REL]=64;l->base[P_FCUT]=119;
        return;
    }
    if(l->role==4 && patch>=BONO_CELLAR_KIT && patch<=BONO_GHOST_KIT){
        l->base[P_CHOR]=l->base[P_DIST]=0;
        l->base[P_LN3]=patch==BONO_CELLAR_KIT?75:92;
        l->base[P_LN4]=patch==BONO_CELLAR_KIT?62:77;
        return;
    }
    unsigned i;
    if(l->role==0 && patch>=BONO_DUB_CHORD && patch<=BONO_LOWPASS_STRINGS)i=patch-BONO_DUB_CHORD;
    else if(l->role==3 && patch>=BONO_WOOD_SUB && patch<=BONO_SLOW_REESE)i=5+patch-BONO_WOOD_SUB;
    else return;
    for(unsigned j=0;j<8;j++)l->base[P_E0+j]=voices[i].engine[j];
    l->base[P_ATK]=voices[i].attack;l->base[P_DEC]=voices[i].decay;
    l->base[P_SUS]=voices[i].sustain;l->base[P_REL]=voices[i].release;
    l->base[P_FCUT]=voices[i].cutoff;l->base[P_FRES]=voices[i].resonance;
    l->base[P_CHOR]=voices[i].chorus;l->base[P_ED_FLT]=voices[i].filter_env;
    l->base[P_LD_FLT]=0;
    if(l->role==3){l->base[P_TRANS]=0;l->base[P_GLIDE]=patch==BONO_WOOD_SUB?0:7;}
}
