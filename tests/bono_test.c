#define BONO_HARNESS_ONLY 1
/* SPDX-License-Identifier: GPL-3.0-only */
#define AMB_MAIN unused_amb_main
#define AMB_TEST_PRODUCTION_LIBRARY 1
#include "amb_native_test.c"

/* The same normal controls that build a personal drum part in Blank Session. */
static void custom_session(void)
{
    amb_fixture_scene(4);
    unsigned k=2;ambr.target=k+1;ambr.edit_layer=k;
    amb_patch(k,4,3);ambr.view=1;ambr.page=4;
    amb_manual_knob(&amb.layer[k],2,1); /* kick on step 1 */
    ambr.cursor=8;amb_manual_knob(&amb.layer[k],2,1);
    ambr.lane=1;ambr.cursor=4;amb_manual_knob(&amb.layer[k],2,1);
    ambr.cursor=12;amb_manual_knob(&amb.layer[k],2,1);
    turn(EN_PRESET,-1);assert(amb_controls.groove[k]==BONO_GRID);
    ambr.target=2;ambr.edit_layer=1;
    turn(EN_PRESET,2);assert(amb_controls.groove[1]==2);
    amb_knob(1,1);assert(amb_controls.section[1]==1); /* body */
    ambr.target=4;ambr.edit_layer=3;
    turn(EN_PRESET,11); /* tine answer on the fourth layer */
    amb.layer[3].reserved=0xa2; /* protect the bass on layer 2 */
    amb_controls.motion[k]=90;
}
static void check_continuation(void)
{
    amb_fixture_scene(0);
    unsigned choices=0;
    for(unsigned bar=24;bar<24+4096;bar+=4){
        unsigned source=bono_phrase_bar(0,1,bar);assert(source>=4 && source<=12);
        choices|=1u<<(source/4);
        for(unsigned pos=1;pos<4;pos++)assert(bono_phrase_bar(0,1,bar+pos)==source+pos);
    }
    assert(choices==14);
    amb.layer[3].reserved=0xa1;
    for(unsigned bar=24;bar<100;bar++)assert(bono_phrase_bar(0,1,bar)==bar%24);
    custom_session();
    uint16_t written[4];memcpy(written,amb.layer[2].drums,sizeof written);
    assert(written[0]==0x0101 && written[1]==0x1010);
    ambr.view=3;ambr.slot=1;amb_save();assert(amb_slot_state[1]==AMB_SAVED);
    amb_fixture_scene(0);assert(amb_read_slot(1)>0);amb_install(&amb_pending);
    assert(amb_sound_locks()==2 && amb_controls.section[1]==1);
    assert(amb_controls.groove[2]==BONO_GRID && !memcmp(written,amb.layer[2].drums,sizeof written));
    for(unsigned i=0;i<32;i++)amb_prepare();
    amb_render(2*FS);assert(trk[2].engine==amb.layer[2].engine && !ambr.handoff[2]);
    unsigned ghost=0;
    for(unsigned step=0;step<1024;step++){
        memset(trk[2].v,0,sizeof trk[2].v);
        bono_grid_step(2,step);
        for(unsigned j=0;j<NVOICE;j++)if(trk[2].v[j].active){
            assert((step&1) && !((written[0]|written[1]) & (1u<<(step&15))));ghost++;break;
        }
    }
    assert(ghost && !memcmp(written,amb.layer[2].drums,sizeof written));
    amb.layer[3].reserved=0xa6;memset(trk[2].v,0,sizeof trk[2].v);
    for(unsigned step=0;step<128;step++)bono_grid_step(2,step);
    for(unsigned j=0;j<NVOICE;j++)assert(!trk[2].v[j].active);
}
int main(int argc,char **argv)
{
    memset(amb_nor,255,sizeof amb_nor);
    ui_power_on();amb_init();fm6_init();
    assert(!strcmp(amb_scene_text(0),"Silt Return"));
    for(unsigned scene=0;scene<5;scene++){
        amb_fixture_scene(scene);
        assert(amb_valid(&amb));
        assert(amb_next_piece(scene,1)==(scene+1)%5);
    }
    amb_fixture_scene(4); /* Build from an empty session, on an arbitrary layer. */
    ambr.view=1;ambr.page=4;ambr.edit_layer=2;ambr.target=3;
    turn(EN_PRESET,1);
    assert(amb_controls.groove[2]==1 && amb.layer[2].generated);
    ambr.view=3;ambr.slot=0;amb_save();
    assert(amb_slot_state[0]==AMB_SAVED);
    amb_fixture_scene(1);
    assert(amb_read_slot(0)>0);
    amb_install(&amb_pending);
    assert(amb_controls.groove[2]==1 && amb_controls.groove[0]==0);
    if(argc<3){check_continuation();puts("Factory bank, user groove, manual hits, locks, save/recall and 4096-bar phrase selection PASS");return 0;}
    unsigned scene=atoi(argv[1]);
    if(scene==4)custom_session();else amb_fixture_scene(scene);
    for(int i=0;i<32;i++)amb_prepare();
    amb_render(FS/2);
    if(argc>4)ensemble_stop_mask=15^(atoi(argv[4])&15);
    seq_start();
    FILE *audio=fopen(argv[2],"wb");assert(audio);
    unsigned frames=(unsigned)(FS*(argc>3?atof(argv[3]):16))/CTL*CTL;
    wav_hdr(audio,frames);
    for(unsigned at=0;at<frames;at+=CTL){
        int32_t out[2*CTL];mix_block(out,CTL);amb_output(out,CTL);
        for(int i=0;i<CTL;i++)wav_put(audio,out[2*i],out[2*i+1]);
    }
    fclose(audio);return 0;
}
