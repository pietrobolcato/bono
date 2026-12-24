/* SPDX-License-Identifier: GPL-3.0-only
 * Splice. The three stock patches and the approved audition, with note-offs
 * interleaved in time order. The factory reset copy owns the first song. */
static unsigned splice_next, splice_frame;

static void bono_splice_begin(int clean)
{
    if(!clean)return;
    static const struct {
        uint8_t role,id,level,attack,release,room,delay;
    } patch[3]={
        {4,BONO_CELLAR_KIT,92,0,30, 6, 0},
        {3,BONO_WOOD_SUB,102,3,32,11, 0},
        {0,BONO_HOLLOW_ORGAN,75,4,30,17,34}
    };
    for(unsigned k=0;k<3;k++){
        amb_patch(k,patch[k].role,patch[k].id);
        amb_layer_t *l=&amb.layer[k];
        l->level=patch[k].level;
        l->base[P_ATK]=patch[k].attack;l->base[P_REL]=patch[k].release;
        l->base[P_REV]=patch[k].room;l->base[P_DLY]=patch[k].delay;
        l->base[P_TRANS]=0;l->base[P_PAN]=k==2?9:0;
    }
    splice_next=splice_frame=0;
    boot_cue_state=CUE_PLAYING;
}

/* Queue the next block at the end of the previous one, on the same
 * CTL boundary as the audition. Leave
 * 48 ms for patch loading. LCD transfers never determine the attack times. */
static void bono_splice_step(unsigned n)
{
#define AT(ms,k,n,v) {((48u+(ms))*FS+999u)/1000u,k,n,v}
    static const struct {uint16_t frame;uint8_t k,n,v;} events[]={
        AT(0,0,36,101), AT(0,1,41,87), AT(50,0,36,0),
        AT(125,0,42,72), AT(150,1,41,0), AT(167,0,42,0),
        AT(250,0,38,70), AT(250,2,60,79), AT(250,2,63,81),
        AT(250,2,67,69), AT(305,0,38,0), AT(324,2,60,0),
        AT(324,2,63,0), AT(324,2,67,0), AT(375,0,42,56),
        AT(413,0,42,0), AT(500,1,48,99), AT(605,1,48,0),
        AT(625,2,60,65), AT(625,2,63,61), AT(625,2,72,55),
        AT(675,2,60,0), AT(675,2,63,0), AT(675,2,72,0)
    };
#undef AT
    splice_frame+=n;
    while(splice_next<NELEM(events) && events[splice_next].frame<=splice_frame){
        unsigned j=splice_next++;
        track_t *part=&trk[events[j].k];
        if(events[j].v)trk_note_on(part,events[j].n,events[j].v);
        else trk_note_off(part,events[j].n);
    }
}

static void bono_splice_end(int clean)
{
    if(!clean)return;
    for(unsigned k=0;k<3;k++){
        amb.layer[k]=amb_reset_piece.layer[k];amb_apply_patch(k);
    }
    if(boot_cue_state==CUE_PLAYING)boot_cue_state=CUE_TAIL;
}
