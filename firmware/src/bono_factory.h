/* SPDX-License-Identifier: GPL-3.0-only */
/* Factory data. Patterns, sounds, and motion are independent per-layer choices. */
static const struct bono_voice {
    uint8_t role,patch,level,attack,release,cutoff,echo,room;
    int8_t pan;
} bono_voices[][4]={
    {{4,1,74,0,42,117,0,10,0},{3,0,76,6,46,78,0,0,0},{0,13,113,2,52,91,34,45,-12},{0,18,75,80,105,89,16,75,15}},
    {{4,3,80,0,46,124,0,13,0},{3,12,110,3,36,79,0,0,0},{2,16,114,3,54,93,25,49,12},{0,4,81,84,109,85,18,85,-18}},
    {{4,6,75,0,47,115,0,13,0},{3,14,68,10,66,67,0,0,0},{2,12,100,3,67,98,36,54,-18},{0,2,85,78,106,76,16,77,13}},
    {{4,0,86,0,56,119,0,27,0},{3,0,82,5,45,72,0,0,0},{0,13,107,2,45,85,29,49,-12},{0,18,79,87,108,82,11,83,17}},
    {{4,5,113,0,42,123,15,22,0},{3,0,88,4,32,69,0,0,0},{0,33,104,0,51,99,56,98,-9},{0,34,82,84,99,82,24,83,16}},
    {{4,9,74,0,37,111,0,8,0},{3,20,68,2,24,68,0,0,0},{0,32,101,0,10,79,40,34,8},{5,1,71,80,83,80,16,48,-12}},
    {{4,9,111,0,40,117,7,15,0},{3,0,105,4,42,79,0,0,0},{7,1,99,1,45,80,79,54,-8},{0,3,91,70,88,76,49,108,13}},
    {{4,5,97,0,42,122,0,15,0},{3,0,80,6,45,71,0,0,0},{0,13,95,3,47,97,47,48,-5},{0,18,80,58,87,89,36,76,14}}
};
static const uint8_t bono_keys[]={3,5,1,6,10,0,5,0};
static const char *const bono_patterns[]={
    "Conductor","Dub pulse","Dub sub","Dub stabs","Dub bed",
    "Broken kit","Broken sub","Broken keys","Strings",
    "Half-time kit","Half-time sub","Tine reply","Slow pad",
    "Cut break","Cut sub","Cut stabs","Cut bed",
    "Tide kit","Tide sub","Clay FM","Tide pad",
    "Hush kit","Twin sub","Dub gate","Tape air",
    "Silver kit","Silver sub","Signals","Cold glass",
    "Orbit kit","Orbit sub","Vocal arc","Sunrise","My grid","ACID","SILVER ACID","MOON ACID"
};
enum { BONO_GRID=33, BONO_ACID, BONO_SILVER, BONO_MOON_ACID,
       BONO_WIRE_GRID=17, BONO_WIRE_ACID=26, BONO_WIRE_SILVER=31 };
/* Never renumber a saved groove or its route seed. Grid owns 17, Acid
 * owns 26 and Silver owns 31. Orbit uses 32–35 and Moon Acid uses 36. */
static unsigned bono_wire_source(unsigned g)
{
    if(g==BONO_MOON_ACID)return g;
    if(g==BONO_SILVER)return BONO_WIRE_SILVER;
    if(g==BONO_ACID)return BONO_WIRE_ACID;
    return g==BONO_GRID?BONO_WIRE_GRID:g+(g>=BONO_WIRE_GRID)+(g>=25)+(g>=29);
}
static unsigned bono_take_bank(unsigned scene)
{
    /* Reuse scored rhythm sections. The last two parts use the same
     * source and grid controls as a hand-built arrangement. */
    static const uint8_t band[]={2,3,5,7,5};
    if(scene>=BONO_LANTERN)return band[scene-BONO_LANTERN];
    return scene<BONO_BLANK?scene:scene>=BONO_GLASS_BUOY?4+scene-BONO_GLASS_BUOY:0;
}
static void amb_make_scene(amb_piece_t *p,unsigned scene)
{
    unsigned bank=bono_take_bank(scene);
    static const uint8_t tempo[]={110,134,144,152,124,124,124,128,135,129,132,138,124,122,106};
    memset(p,0,sizeof *p);
    p->magic=AMB_MAGIC;p->version=AMB_VERSION;
    amb_policy_init(&p->policy,0x424f4e00u+scene);
    p->release_ms=1500;p->master=scene==3?797:850;p->key=scene==BONO_BLANK?0:bono_keys[bank];
    p->evolve[0]=100;p->evolve[1]=35;p->evolve[2]=20;p->evolve[3]=15;
    for(unsigned i=0;i<G_COUNT;i++)p->global[i]=GP[i].def;
    p->global[G_BPM]=tempo[scene];p->global[G_RTYPE]=5;p->global[G_RSIZE]=88;
    p->global[G_RDAMP]=88;p->global[G_DTYPE]=bank?3:0;p->global[G_DTIME]=bank?1:0;
    p->global[G_DMIX]=89;p->global[G_DFDBK]=bank?63:74;p->global[G_DCOLOR]=54;
    p->global[G_DPING]=1;p->global[G_CLIP]=0;p->global[G_CDEPTH]=35;
    p->global[G_CRATE]=17;p->global[G_DMOD]=22;
    if(bank>=4){
        p->global[G_DFDBK]=97;p->global[G_DCOLOR]=bank==4?86:81;
        p->global[G_DTIME]=4;p->global[G_DMIX]=bank==4?118:113;
        p->global[G_RSIZE]=bank==4?107:98;p->global[G_RDAMP]=bank==4?70:57;
    }
    for(unsigned k=0;k<4;k++){
        const struct bono_voice *v=&bono_voices[bank][k];
        amb_layer_t *l=&p->layer[k];
        l->mode=v->role==0?3:2;l->density=35;l->follow=100;l->speed=1;
        amb_fill_patch(l,p->key,k,v->role,v->patch);
        l->generated=scene!=BONO_BLANK;l->level=v->level;
        memset(l->macro,64,sizeof l->macro);memset(l->velocity,76,sizeof l->velocity);
        memset(l->notes,0,sizeof l->notes);memset(l->drums,0,sizeof l->drums);
        l->base[P_TRANS]=0;l->base[P_GLIDE]=k==1?13:0;
        l->base[P_ATK]=v->attack;l->base[P_REL]=v->release;l->base[P_FCUT]=v->cutoff;
        l->base[P_DLY]=v->echo;l->base[P_REV]=scene==3 && k==0?0:v->room;l->base[P_PAN]=v->pan;
        l->base[P_CHOR]=k==3?15:0;
        if(k==2)l->base[P_VOICE]=V_POLY;
        if(k==1)l->base[P_DIST]=0;
        if(k==0){l->base[P_E3]=bank?52:44;l->base[P_E7]=4;}
        if(bank==4 && k==2){
            /* A short falling strike with an inharmonic tail. */
            l->base[P_E1]=2;l->base[P_E2]=57;l->base[P_E3]=14;
            l->base[P_E5]=10;l->base[P_E7]=5;l->base[P_DEC]=31;
            l->base[P_SUS]=4;l->base[P_ED_PIT]=15;l->base[P_ED_FLT]=7;
        }
        if(bank==5 && !k){
            l->base[P_E1]=53;l->base[P_E2]=56;l->base[P_E3]=42;
            l->base[P_E4]=60;l->base[P_LN4]=85;
        }
        if(bank==5 && k==1){
            l->base[P_E1]=0;l->base[P_E2]=15;l->base[P_E3]=23;l->base[P_E5]=11;
            l->base[P_DEC]=34;l->base[P_SUS]=19;
        }
        if(bank==5 && k==2){
            l->base[P_E1]=14;l->base[P_E2]=80;l->base[P_E3]=10;l->base[P_E4]=62;
            l->base[P_E5]=82;l->base[P_E6]=33;l->base[P_FTYPE]=2;
            l->base[P_DEC]=35;l->base[P_SUS]=13;l->base[P_ED_FLT]=22;
            l->base[P_ED_PIT]=-2;l->base[P_CHOR]=13;l->base[P_LRATE]=22;l->lfo_depth=23;
        }
        if(bank==5 && k==3){
            l->base[P_E1]=61;l->base[P_E2]=82;l->base[P_E3]=78;l->base[P_E4]=43;
            l->base[P_E5]=46;l->base[P_E6]=73;l->base[P_E7]=41;
        }
        p->grain[k][1]=50;p->grain[k][3]=20;
    }
    if(scene==BONO_QUICKSILVER){
        amb_layer_t *l=p->layer+2;
        l->speed=0;l->base[P_VOICE]=V_MONO;
        l->macro[0]=54;l->macro[1]=87;l->macro[2]=68;l->macro[3]=58;
        l->base[P_LRATE]=-2;l->lfo_depth=48;l->base[P_GLIDE]=58;l->base[P_CHOR]=10;
        p->global[G_DFDBK]=93;p->global[G_DCOLOR]=68;p->global[G_DMIX]=115;
        p->global[G_RSIZE]=110;p->global[G_RDAMP]=60;
    }
    amb_anchor_master(p);
}

/* Two written arrangements from the Travel audition. The Blank base supplies
 * the same mix and knob values used when they were played in the editor. */
static void bono_stage_grid(amb_piece_t *p,amb_song_controls_t *c,unsigned scene)
{
    int ghost=scene==BONO_GHOST_SIDING;
    static const uint8_t sounds[2][4][2]={
        {{0,18},{3,0},{4,3},{0,18}},
        {{0,18},{4,BONO_SPARSE_TICKS},{3,BONO_WOOD_SUB},{2,0}}
    };
    static const uint8_t source[2][4]={{4,2,BONO_GRID,11},{16,BONO_GRID,BONO_GRID,0}};
    for(unsigned k=0;k<4;k++){
        amb_layer_t *l=&p->layer[k];
        unsigned role=sounds[ghost][k][0],patch=sounds[ghost][k][1];
        if(l->role!=role || l->patch!=patch)amb_fill_patch(l,p->key,k,role,patch);
        l->generated=!ghost || k==0 || k==3;
        c->groove[k]=source[ghost][k];
        c->groove_shift[k]=ghost?13:0;
    }
    if(ghost){
        p->policy.seed=93481;p->global[G_BPM]=128;
        const uint16_t drums[]={0x2141,0x1010,0x4444,0x8000};
        memcpy(p->layer[1].drums,drums,sizeof drums);
        static const uint8_t steps[]={0,5,10,14},notes[]={36,43,39,46};
        for(unsigned j=0;j<NELEM(steps);j++){
            p->layer[2].notes[steps[j]]=notes[j];
            p->layer[2].velocity[steps[j]]=90;
        }
        p->layer[3].base[P_DLY]=37;p->layer[3].base[P_REV]=65;
        c->schema=14; /* control-trailer layout used by the captured save */
    }else{
        p->layer[2].drums[0]=0x0101;p->layer[2].drums[1]=0x1010;
        c->motion[2]=90;c->section[1]=1;
        p->layer[3].reserved=0xa2; /* keep the second layer's sub locked */
    }
}

/* Songs select the same independent parts available via SEQ. */
static void bono_nocturne(amb_piece_t *p,amb_song_controls_t *c,unsigned scene)
{
    unsigned i=scene-BONO_LANTERN;
    static const uint8_t score[][6]={
        /* front, back, front line, back line, front level, back level */
        {BONO_MEZZO,BONO_ARIA,31,BONO_GRID,100,81},
        {BONO_ARIA,BONO_BLUE,BONO_GRID,32,88,103},
        {1,BONO_MOON,BONO_MOON_ACID,32,75,65},
        {BONO_IDEA,BONO_BLUE,BONO_GRID,32,75,107},
        {2,BONO_OCHRE,BONO_GRID,32,95,76} /* Muted Cornet, voiced for this take. */
    };
    static const uint8_t lines[5][16]={
        {0,0,0,0, 0,68,71,0, 0,0,0,0, 0,63,66,0},
        {0,0,66,0,73,76,0,0, 0,0,0,81,0,78,76,0},
        {0}, /* Moon Acid reads its own score. */
        {60,0,67,0,74,0,0,63,0,67,0,72,0,0,70,0},
        {0,0,79,77,0,75,74,0,0,0,70,0,72,0,0,0}
    };
    p->global[G_DTIME]=4;p->global[G_DFDBK]=i==0?86:75;
    p->global[G_DMIX]=108;p->global[G_DCOLOR]=69;
    p->global[G_RSIZE]=106;p->global[G_RDAMP]=63;
    c->groove[1]=30;
    for(unsigned j=0;j<2;j++){
        unsigned k=2+j,src=score[i][2+j];
        amb_layer_t *l=p->layer+k;
        amb_fill_patch(l,p->key,k,(src==BONO_MOON_ACID || (i==4 && !j))?7:0,score[i][j]);
        c->groove[k]=src;l->level=score[i][4+j];l->mode=src==32?3:2;
        if(bono_solar(l))c->second[k]=solar_motion(l->patch);
        if(bono_opera(l)){
            l->base[P_ATK]=i?20:31;l->base[P_REL]=57;
            l->base[P_DLY]=j?76:55;l->base[P_REV]=91;l->base[P_PAN]=j?18:-12;
        }
        if(src==BONO_GRID){
            l->speed=i==3?0:3;
            memcpy(l->notes,lines[i],16);
            for(unsigned n=0;n<16;n++)l->velocity[n]=(n*29%47)+64;
        }
    }
    amb_layer_t *lead=p->layer+2,*bed=p->layer+3;
    if(!i){
        /* Lower Moon Glass by an octave so its long notes support the
         * duet. Sunrise has rests between its chord passages. */
        amb_layer_t *low=p->layer+1;
        amb_fill_patch(low,p->key,1,0,BONO_MOON);
        c->second[1]=solar_motion(BONO_MOON);c->groove[1]=32;
        low->level=72;low->mode=3;low->base[P_TRANS]=-12;
        low->base[P_ATK]=58;low->base[P_REV]=83;low->base[P_REL]=73;
        low->base[P_DLY]=43;low->base[P_E4]=91;
        p->layer[0].level=97;lead->base[P_REL]=47;bed->base[P_REL]=45;
    }
    if(i==1){
        p->layer[0].level=104;c->groove[1]=14;
        lead->base[P_DLY]=76;bed->base[P_E4]=111;
    }
    if(i==2){
        amb_layer_t *low=p->layer+1;
        amb_fill_patch(low,p->key,1,0,BONO_OCHRE);
        p->layer[0].level=105;c->groove[0]=17;c->groove[1]=22;
        low->base[P_E4]=52;low->base[P_REL]=36;low->level=78;low->mode=2;low->base[P_CHOR]=18;
        low->base[P_REV]=10;low->base[P_PAN]=0;low->base[P_ATK]=6;
        lead->speed=0;lead->macro[0]=54;lead->base[P_GLIDE]=46;lead->base[P_LRATE]=-3;lead->lfo_depth=35;
        lead->base[P_DLY]=68;lead->base[P_REV]=41;
        bed->base[P_E4]=91;bed->base[P_DLY]=54;
    }
    if(i==3){p->layer[0].level=105;lead->base[P_DLY]=76;bed->base[P_E4]=115;bed->base[P_REL]=92;}
    if(i==4){
        p->layer[0].level=110;c->groove[0]=21;
        /* Far Cornet plays over eight bars, with air between the answers. */
        static const uint8_t accents[]={83,70,68,75,85,66,85,70,73,58,64,75,92,70,58,79};
        memcpy(lead->velocity,accents,sizeof accents);
        int16_t *b=lead->base;
        b[P_ATK]=37;b[P_DEC]=69;b[P_SUS]=98;b[P_REL]=64;
        b[P_GLIDE]=25;b[P_GLMODE]=1;b[P_CHOR]=23;b[P_REV]=96;b[P_DLY]=72;
        b[P_E4]=59;b[P_E2]=54;b[P_E1]=8;b[P_E6]=11;b[P_E5]=22;
        b[P_ED_FLT]=9;b[P_FCUT]=108;b[P_PAN]=9;b[P_LRATE]=13;lead->lfo_depth=13;
        bed->base[P_ATK]=61;bed->base[P_REL]=92;bed->base[P_E4]=83;bed->base[P_REV]=92;
    }
}
