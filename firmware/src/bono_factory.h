/* SPDX-License-Identifier: GPL-3.0-only */
/* Factory data. Patterns, sounds, and motion are independent per-layer choices. */
static const struct bono_voice {
    uint8_t role,patch,level,attack,release,cutoff,echo,room;
    int8_t pan;
} bono_voices[4][4]={
    {{4,1,74,0,42,117,0,10,0},{3,0,76,6,46,78,0,0,0},{0,13,113,2,52,91,34,45,-12},{0,18,75,80,105,89,16,75,15}},
    {{4,3,80,0,46,124,0,13,0},{3,12,110,3,36,79,0,0,0},{2,16,114,3,54,93,25,49,12},{0,4,81,84,109,85,18,85,-18}},
    {{4,6,75,0,47,115,0,13,0},{3,14,68,10,66,67,0,0,0},{2,12,100,3,67,98,36,54,-18},{0,2,85,78,106,76,16,77,13}},
    {{4,0,86,0,56,119,0,27,0},{3,0,82,5,45,72,0,0,0},{0,13,107,2,45,85,29,49,-12},{0,18,79,87,108,82,11,83,17}}
};
static const uint8_t bono_keys[]={3,5,1,6};
static const char *const bono_patterns[]={
    "Conductor","Dub pulse","Dub sub","Dub stabs","Dub bed",
    "Broken kit","Broken sub","Broken keys","Strings",
    "Half-time kit","Half-time sub","Tine reply","Slow pad",
    "Cut break","Cut sub","Cut stabs","Cut bed","My grid"
};
enum { BONO_GRID=NELEM(bono_patterns)-1 };
static void amb_make_scene(amb_piece_t *p,unsigned scene)
{
    unsigned bank=scene<4?scene:0;
    static const uint8_t tempo[]={110,134,144,152,124};
    memset(p,0,sizeof *p);
    p->magic=AMB_MAGIC;p->version=AMB_VERSION;
    amb_policy_init(&p->policy,0x424f4e00u+scene);
    p->release_ms=1500;p->master=scene==3?797:850;p->key=scene<4?bono_keys[bank]:0;
    p->evolve[0]=100;p->evolve[1]=35;p->evolve[2]=20;p->evolve[3]=15;
    for(unsigned i=0;i<G_COUNT;i++)p->global[i]=GP[i].def;
    p->global[G_BPM]=tempo[scene];p->global[G_RTYPE]=5;p->global[G_RSIZE]=88;
    p->global[G_RDAMP]=88;p->global[G_DTYPE]=bank?3:0;p->global[G_DTIME]=bank?1:0;
    p->global[G_DMIX]=89;p->global[G_DFDBK]=bank?63:74;p->global[G_DCOLOR]=54;
    p->global[G_DPING]=1;p->global[G_CLIP]=0;p->global[G_CDEPTH]=35;
    p->global[G_CRATE]=17;p->global[G_DMOD]=22;
    for(unsigned k=0;k<4;k++){
        const struct bono_voice *v=&bono_voices[bank][k];
        amb_layer_t *l=&p->layer[k];
        l->mode=v->role==0?3:2;l->density=35;l->follow=100;l->speed=1;
        amb_fill_patch(l,p->key,k,v->role,v->patch);
        l->generated=scene<4;l->level=v->level;
        memset(l->macro,64,sizeof l->macro);memset(l->velocity,76,sizeof l->velocity);
        memset(l->notes,0,sizeof l->notes);memset(l->drums,0,sizeof l->drums);
        l->base[P_TRANS]=0;l->base[P_GLIDE]=k==1?13:0;
        l->base[P_ATK]=v->attack;l->base[P_REL]=v->release;l->base[P_FCUT]=v->cutoff;
        l->base[P_DLY]=v->echo;l->base[P_REV]=scene==3 && k==0?0:v->room;l->base[P_PAN]=v->pan;
        l->base[P_CHOR]=k==3?15:0;
        if(k==2)l->base[P_VOICE]=V_POLY;
        if(k==1)l->base[P_DIST]=0;
        if(k==0){l->base[P_E3]=bank?52:44;l->base[P_E7]=4;}
        p->grain[k][1]=50;p->grain[k][3]=20;
    }
    amb_anchor_master(p);
}
