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
    amb_patch(k,4,3);ambr.view=1;ambr.page=4;ambr.bank=0;
    ambr.cursor=ambr.lane=0;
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
static void check_interplay(void)
{
    amb_fixture_scene(0);
    ambr.view=2;ambr.page=2;ambr.bank=0;
    assert(!bono_follows(2) && bono_source(2)==3);
    press(B_EDIT);assert(ambr.bank);
    assert(amb_screen_card(&amb.layer[0])==H_bono_layers && amb_help_pages(0)==5);
    for(unsigned k=0;k<4;k++)assert(amb_knob_card(&amb.layer[0],k)==H_bono_layers+1);
    amb_knob(2,1);assert(bono_follows(2));
    amb_knob(2,1);assert(bono_follows(2) && !bono_follows(0));
    press(B_EDIT);assert(!ambr.bank);
    ambr.view=1;ambr.page=4;ambr.edit_layer=2;amb_knob(1,1);
    assert(bono_section(2)==1 && bono_follows(2));
    ambr.view=3;ambr.slot=2;amb_save();amb_fixture_scene(0);
    assert(!bono_follows(2) && amb_read_slot(2)>0);amb_install(&amb_pending);
    assert(bono_follows(2) && bono_section(2)==1);
    for(unsigned step=0;step<64;step++)
        assert(!!bono_allow_hit(2,step,2)==(step/16==2));
    for(unsigned step=128;step<192;step++)assert(!bono_allow_hit(2,step,5));
    unsigned sparse=0,swell=0;
    for(unsigned step=0;step<128;step++)swell+=bono_allow_hit(2,step,AMB_SWELL_REST);
    assert(swell>0 && swell<128);
    for(unsigned step=0;step<256;step++)assert(bono_allow_hit(2,step,AMB_BLEND));
    custom_session(); /* Let L3 finish handing off to its drum kit. */
    for(unsigned i=0;i<32;i++)amb_prepare();
    amb_render(2*FS);
    amb.layer[0].base[P_MUTE]=1;amb.layer[1].base[P_MUTE]=1;
    assert(!bono_allow_hit(3,0,3) && bono_allow_hit(3,1,3));
    ensemble_stop_mask|=4;assert(bono_allow_hit(3,0,3));ensemble_stop_mask=0;
    for(unsigned step=0;step<128;step++)if(bono_allow_hit(3,step,AMB_SPARSE_TALK)){
        assert(!((step+3)%3) && !bono_anchor_hit(2,BONO_GRID,step));sparse++;
    }
    assert(sparse);
    amb_fixture_scene(4);ambr.view=2;ambr.page=2;ambr.bank=1;
    amb_knob(0,1);assert(!bono_follows(0) && !amb.layer[0].generated);
}
static void check_scored_attacks(void)
{
    amb_fixture_scene(0); /* Compare the scored kit and stabs over four bars. */
    for(unsigned k=0;k<4;k++)trk[k].engine=amb.layer[k].engine;
    memset(ambr.handoff,0,sizeof ambr.handoff);
    amb_controls.section[2]=BONO_FOLLOW;
    amb.policy.active[2]=AMB_BAR_RELAY;
    bono_reset();
    unsigned stabs=0,kit=0;
    while(bono_time.bar<4){
        bono_tick(CTL);
        unsigned bar=bono_cursor[2].bar;
        if(bono_cursor[2].count){assert(bar==2);stabs++;}
        if(bono_cursor[0].count && bar!=2)kit++;
    }
    assert(stabs && kit);
    bono_reset();amb.policy.active[2]=AMB_STAGGER;
    while(bono_time.phase<(FS*240u)*6ull/16) {
        bono_tick(CTL);assert(!bono_cursor[2].source);
    }
    bono_tick(CTL);assert(bono_cursor[2].source && bono_cursor[2].stagger==6);
    amb_controls.section[2]=0;bono_tick(CTL);assert(!bono_cursor[2].stagger);
    bono_reset();
}
static void check_grid_and_slices(void)
{
    custom_session();
    for(unsigned i=0;i<32;i++)amb_prepare();
    amb_render(2*FS);
    amb_controls.section[2]|=BONO_FOLLOW;
    amb.policy.active[2]=AMB_BAR_RELAY;
    memset(trk[2].v,0,sizeof trk[2].v);
    amb_layer_step(2,0,15);
    for(unsigned v=0;v<NVOICE;v++)assert(!trk[2].v[v].active);
    amb_layer_step(2,32,15);
    unsigned sounding=0;
    for(unsigned v=0;v<NVOICE;v++)sounding+=!!trk[2].v[v].active;
    assert(sounding && amb.layer[2].drums[0]==0x0101);
    amb_fixture_scene(3);
    for(unsigned i=0;i<32;i++)amb_prepare();
    amb_render(2*FS);
    for(unsigned follow=0;follow<2;follow++){
        bono_reset();bono_time.bar=8;
        amb.policy.active[2]=AMB_SWELL_REST;
        amb_controls.section[0]=follow?BONO_FOLLOW:0;
        while(bono_time.bar==8)bono_tick(CTL);
        assert(!!bono_heads[0][0].left==!follow);
    }
    bono_reset();
}
/* A score fingerprint uses actual substep timing, velocity and pitch. */
static uint32_t score_attacks(unsigned k,unsigned source,int shift,unsigned drum)
{
    uint32_t hash=17;
    amb_controls.groove_shift[k]=shift;
    for(unsigned bar=8;bar<12;bar++){
        struct bono_bar_reader r;bono_reader_open(&r,k,source,bar);
        unsigned bank;int i;
        while((i=bono_reader_next(&r,65535,bar,&bank))>=0){
            unsigned code=bono_gesture(i).code;
            if(code<128 || (drum<4 && bono_drum_lane(code&127)!=drum))continue;
            hash=hash*31u+bono_phase[i];hash=hash*31u+code;hash=hash*31u+bono_gesture(i).value;
        }
    }
    return hash;
}
static void check_travel_phrases(void)
{
    amb_fixture_scene(0);
    for(unsigned drum=0;drum<3;drum++){
        uint32_t first=score_attacks(0,1,0,drum),next=score_attacks(0,5,0,drum);
        assert(first!=next);
        for(int pos=1;pos<=4;pos++)
            assert(score_attacks(0,1,pos,drum)==(pos>=bono_cross_at(0,(unsigned[]){36,38,42}[drum])?next:first));
    }
    uint32_t comparison=score_attacks(1,2,0,4);
    assert(score_attacks(1,2,2,4)==comparison);
    comparison=score_attacks(1,6,0,4);
    assert(score_attacks(1,2,3,4)==comparison);
    comparison=score_attacks(0,1,0,2);
    assert(score_attacks(0,1,-2,2)!=comparison);
    comparison=score_attacks(2,7,0,4);
    assert(score_attacks(2,3,4,4)==comparison);
    custom_session();
    amb_layer_t written=amb.layer[2];unsigned base=0,changed=0;
    for(unsigned step=0;step<16;step++){
        amb_controls.groove_shift[2]=0;base|=!!(bono_drum_grid(2,step)&2)<<step;
        amb_controls.groove_shift[2]=2;changed|=!!(bono_drum_grid(2,step)&2)<<step;
        assert(!!(bono_drum_grid(2,step)&1)==((written.drums[0]>>step)&1u));
    }
    assert(base && changed && base!=changed && !memcmp(&amb.layer[2],&written,sizeof written));
}
/* Sound IDs on disk stay stable when the panel order changes. */
static void check_palette(void)
{
    amb_fixture_scene(0);
    for(unsigned role=0;role<8;role++)if(role!=5){
        for(unsigned id=0;id<amb_sound_count(role);id++)
            assert(amb_sound_from_browser(role,amb_sound_to_browser(role,id))==id);
    }
    static const unsigned favourite_leads[]={0,1,7,2};
    for(unsigned pos=0;pos<NELEM(favourite_leads);pos++)
        assert(amb_sound_from_browser(7,pos)==favourite_leads[pos]);
    assert(amb_sound_from_browser(3,4)==19);
    assert(amb_sound_from_browser(4,3)==BONO_SPARSE_TICKS);
    bono_mix_scope(BONO_SOUNDS);
    amb_layer_t bed=amb.layer[3];
    ambr.view=0;turn(EN_ALGO,4);
    assert(amb.layer[2].patch==BONO_TAPE_CHORD && amb.layer[3].patch==6);
    turn(EN_ALGO,-4);assert(!memcmp(&amb.layer[3],&bed,sizeof bed));
    amb_fixture_scene(4);
    bono_mix_scope(BONO_SOUNDS);
    amb_patch(2,0,BONO_HOLLOW_ORGAN);amb_patch(3,0,BONO_LOWPASS_STRINGS);
    ambr.view=0;turn(EN_ALGO,4);
    assert(amb.layer[2].patch!=BONO_HOLLOW_ORGAN && amb.layer[3].patch==4);
    amb_fixture_scene(0);
}
static void check_algorithm_travel(void)
{
    amb_fixture_scene(0);
    amb_piece_t home=amb;
    assert(bono_scope()==BONO_BOTH);
    ambr.view=2;ambr.page=6;turn(EN_PRESET,1);
    assert(bono_scope()==BONO_GROOVE);
    ambr.view=0;turn(EN_ALGO,4);
    assert(travel.wanted==4 && amb_controls.groove_shift[0]==4);
    for(unsigned k=0;k<4;k++)assert(!memcmp(&amb.layer[k],&home.layer[k],sizeof home.layer[k]));
    turn(EN_ALGO,-4);
    for(unsigned k=0;k<4;k++)assert(!amb_controls.groove_shift[k]);
    ambr.view=2;ambr.page=6;turn(EN_PRESET,1);
    assert(bono_scope()==BONO_SOUNDS);
    ambr.view=0;turn(EN_ALGO,4);
    assert(amb.layer[1].patch!=home.layer[1].patch);
    for(unsigned k=0;k<4;k++){
        assert(!amb_controls.groove_shift[k]);
        assert(amb.layer[k].mode==home.layer[k].mode && amb.layer[k].generated==home.layer[k].generated);
    }
    turn(EN_ALGO,-4);
    assert(!memcmp(amb.layer,home.layer,sizeof home.layer));
    ambr.view=2;ambr.page=6;turn(EN_PRESET,1);
    ambr.view=0;song.playing=1;turn(EN_ALGO,4);
    assert(!amb_controls.groove_shift[0]);bono_mix_boundary(0);
    assert(amb_controls.groove_shift[0]==1);
    amb.layer[3].reserved=0xa1;
    bono_mix_boundary(0);bono_mix_boundary(0);bono_mix_boundary(0);
    assert(amb_controls.groove_shift[0]==1 && amb_controls.groove_shift[1]==4);
    song.playing=0;ambr.view=3;ambr.slot=5;amb_save();
    amb_fixture_scene(1);assert(amb_read_slot(5)>0);amb_install(&amb_pending);
    assert(!travel.wanted && amb_controls.groove_shift[0]==1 && amb_controls.groove_shift[1]==4);
    amb_fixture_scene(0);
}
static void check_groove_first(void)
{
    amb_fixture_scene(0);
    amb_piece_t home=amb;
    ambr.view=0;song.playing=1;
    for(int pos=1;pos<=8;pos++){
        if(pos==1 || pos==5)turn(EN_ALGO,4);
        bono_mix_boundary(0);
        assert(bono_mix.position==pos);
        for(unsigned k=0;k<4;k++){
            assert(amb_controls.groove_shift[k]==pos);
            if(k==2 && pos==8)assert(amb.layer[k].patch==BONO_TAPE_CHORD);
            else assert(!memcmp(&amb.layer[k],&home.layer[k],sizeof home.layer[k]));
        }
    }
    song.playing=0;ambr.view=3;ambr.slot=4;amb_save();
    amb_fixture_scene(1);assert(amb_read_slot(4)>0);amb_install(&amb_pending);
    assert(!bono_mix.position && amb_controls.groove_shift[2]==8);
    assert(amb.layer[2].patch==BONO_TAPE_CHORD && amb.layer[1].patch==home.layer[1].patch);

    /* Two foreground voices on a personal grid. A locked first choice
     * leaves the other voice free. Unlocking it doesn't move the handoff. */
    amb_fixture_scene(4);ambr.view=0;
    amb_patch(0,0,BONO_DUB_CHORD);amb_patch(1,0,BONO_DUB_CHORD);
    amb_patch(2,0,BONO_LOWPASS_STRINGS);amb_patch(3,3,BONO_DUB_FELT);
    amb.layer[3].reserved=0xa1;
    turn(EN_ALGO,8);
    assert(amb.layer[0].patch==BONO_DUB_CHORD && amb.layer[1].patch==BONO_TAPE_CHORD);
    amb.layer[3].reserved=0xa0;turn(EN_ALGO,8);
    assert(amb.layer[0].patch==BONO_DUB_CHORD && amb.layer[1].patch!=BONO_DUB_CHORD && amb.layer[1].patch!=BONO_TAPE_CHORD);
    assert(amb.layer[2].patch==BONO_LOWPASS_STRINGS && amb.layer[3].patch==BONO_DUB_FELT);
    turn(EN_ALGO,-12);
    assert(amb.layer[1].patch==BONO_DUB_CHORD && amb_controls.groove_shift[1]==4);
    turn(EN_ALGO,-4);assert(!travel.ready && !amb_controls.groove_shift[1]);

    amb_fixture_scene(0);ambr.view=0;amb.layer[3].reserved=0xa4;
    turn(EN_ALGO,8);
    for(unsigned k=0;k<4;k++)assert(amb.layer[k].patch==home.layer[k].patch);

    /* The panel queues the same last step as a turn and the transport lands it. */
    amb_fixture_scene(0);ambr.view=0;turn(EN_ALGO,7);song.playing=1;
    turn(EN_ALGO,1);
    assert(travel.wanted==8 && bono_mix.position==7);
    bono_mix_boundary(0);
    assert(amb.layer[2].patch==BONO_TAPE_CHORD);
    for(unsigned k=0;k<4;k++)if(k!=2)assert(amb.layer[k].patch==home.layer[k].patch);
    song.playing=0;bono_mix_scope(1);assert(bono_scope()==BONO_GROOVE);
    assert(amb.layer[2].patch==home.layer[2].patch && amb_controls.groove_shift[2]==8);
    puts("Both: groove first, one foreground voice, Auto clock, locks, reverse and recall PASS");
}
static void check_sound_fit(void)
{
    amb_fixture_scene(0);ambr.view=0;
    amb_layer_t chord=amb.layer[2];
    uint64_t seen=0;
    unsigned outward[7];
    for(unsigned i=0;i<NELEM(outward);i++){
        turn(EN_ALGO,8);
        unsigned patch=outward[i]=amb.layer[2].patch;
        assert(patch!=BONO_HOLLOW_ORGAN && patch!=chord.patch);
        assert(!(seen&(1ull<<patch)));seen|=1ull<<patch;
        assert(amb.layer[2].base[P_DLY]==chord.base[P_DLY]);
        assert(amb.layer[2].base[P_REV]==chord.base[P_REV]);
        assert(amb.layer[2].base[P_ATK]<=chord.base[P_ATK]+8);
        if(bono_mix.position<21)assert(amb.layer[1].patch==BONO_ROUND_SUB);
        if(bono_mix.position<36)assert(amb.layer[3].patch==18);
    }
    for(unsigned round=0;round<4;round++){
        uint64_t next=0;
        for(unsigned i=0;i<NELEM(outward);i++){
            turn(EN_ALGO,8);next|=1ull<<amb.layer[2].patch;
        }
        assert(next==seen);
    }
    turn(EN_ALGO,-(int)(8*4*NELEM(outward)));
    assert(amb.layer[2].patch==outward[NELEM(outward)-1]);
    for(int n=(int)NELEM(outward)-2;n>=0;n--){turn(EN_ALGO,-8);assert(amb.layer[2].patch==outward[n]);}
    turn(EN_ALGO,-8);assert(!memcmp(&amb.layer[2],&chord,sizeof chord));

    /* A different player can put that first choice on a second layer. */
    amb_patch(3,0,outward[0]);amb.layer[3].level=75;
    turn(EN_ALGO,8);assert(amb.layer[2].patch!=outward[0]);
    turn(EN_ALGO,-8);amb.layer[3].base[P_MUTE]=1;
    turn(EN_ALGO,8);assert(amb.layer[2].patch==outward[0]);
    puts("Seven distinct voices across five rounds, ensemble-aware ranking, room sends and return path PASS");
}

/* These checks run against the score reader and the same encoder as the panel. */
static void check_deep_travel(void)
{
    for(unsigned scene=0;scene<4;scene++){
        amb_fixture_scene(scene);ambr.view=0;
        amb_piece_t start=amb;
        unsigned heard[4];
        turn(EN_ALGO,29);
        for(unsigned k=0;k<4;k++){
            assert(amb_controls.groove_shift[k]==29);
            heard[k]=amb.layer[k].patch;
        }
        assert(heard[0]!=start.layer[0].patch && heard[2]!=start.layer[2].patch);
        if(!scene)assert(amb.layer[2].engine!=ENGI_AMB_A22);
        for(unsigned k=0;k<3;k+=2){
            unsigned source=amb_controls.groove[k];
            assert(score_attacks(k,source,29,4)!=score_attacks(k,source,13,4));
            amb_controls.groove_shift[k]=29;
        }
        ambr.view=3;ambr.slot=6;amb_save();if(ambr.overwrite)amb_save();
        ambr.view=0;turn(EN_ALGO,-29);
        assert(!travel.ready && !memcmp(amb.layer,start.layer,sizeof start.layer));
        assert(amb_read_slot(6)>0);amb_install(&amb_pending);ambr.view=0;
        turn(EN_ALGO,5);turn(EN_ALGO,-5);
        for(unsigned k=0;k<4;k++)assert(amb.layer[k].patch==heard[k] && amb_controls.groove_shift[k]==29);
    }
    custom_session();ambr.view=0;
    amb_layer_t kit=amb.layer[2],bass=amb.layer[1];
    turn(EN_ALGO,13);unsigned early=0,late=0;
    for(unsigned step=0;step<32;step++)early=early*31+bono_drum_grid(2,step);
    turn(EN_ALGO,16);
    for(unsigned step=0;step<32;step++)late=late*31+bono_drum_grid(2,step);
    assert(early!=late && amb.layer[2].patch!=kit.patch && !memcmp(kit.drums,amb.layer[2].drums,sizeof kit.drums));
    assert(!memcmp(&amb.layer[1],&bass,sizeof bass));
    turn(EN_ALGO,-29);assert(!memcmp(&kit,&amb.layer[2],sizeof kit));
    /* Every deep edit of a drum lane can be mapped back to its written step
     * when the player captures the current bar, including half-time snares. */
    for(int pos=16;pos<128;pos++)for(unsigned bar=0;bar<4;bar++){
        static const uint8_t drums[]={36,38,42,50};
        for(unsigned lane=0;lane<4;lane++){
            unsigned slots=0;
            for(unsigned step=0;step<16;step++)
                slots|=1u<<(bono_grid_slot(pos,0,drums[lane],bar*16+step)&15);
            assert(slots==65535u);
        }
    }
    puts("Long Travel: four arrangements, authored attacks, personal drum grid, lock, save and return PASS");
}

/* A kit borrowed during Travel should carry the pulse through the donor's
 * written breakdown. An explicitly selected Break still plays its rests. */
static void check_travel_handoff(void)
{
    amb_fixture_scene(0);ambr.view=0;
    for(unsigned bar=17;bar<=18;bar++){
        amb_controls.groove_shift[0]=(int)bar-4;
        assert(bono_score_hits(0,1,bar));
    }
    amb_controls.section[0]=2;
    assert(bono_donor_bar(0,13,17,13)==17);
    uint64_t beds=0;
    for(unsigned scene=0;scene<4;scene++){
        amb_fixture_scene(scene);ambr.view=0;turn(EN_ALGO,40);
        beds|=1ull<<amb.layer[3].patch;
    }
    assert((beds&(beds-1)) && __builtin_popcountll(beds)>=3);
    amb_fixture_scene(0);ambr.view=0;turn(EN_ALGO,40);
    bono_time.bar=46;
    unsigned chords=bono_source(2),reply=bono_reply_mask(2,chords,bono_time.bar);
    assert(reply && bono_reply_pitch(2,chords,bono_time.bar,0));
    assert(bono_grid_bits(2,0)==reply && bono_capture(2));
    for(unsigned step=0;step<16;step++){
        unsigned at=bono_time.bar*16+step;
        unsigned slot=bono_grid_slot(40,2,0,at)&15;
        unsigned note=amb.layer[2].notes[slot];
        assert(!!note==!!(reply&(1u<<step)));
        if(note)assert(note==bono_reply_pitch(2,chords,bono_time.bar,step));
    }
    unsigned expected[4];
    for(unsigned lane=0;lane<4;lane++)expected[lane]=bono_grid_bits(0,lane);
    assert(expected[0] && expected[1] && bono_capture(0));
    for(unsigned step=0;step<16;step++){
        unsigned hits=bono_drum_grid(0,bono_time.bar*16+step);
        for(unsigned lane=0;lane<4;lane++)
            assert(((hits>>lane)&1)==((expected[lane]>>step)&1));
    }
    puts("Travel replies and captured kit match the step display PASS");
}

static void check_flow_clock(void)
{
    amb_fixture_scene(0);ambr.view=2;ambr.page=6;
    amb_controls.walk[4]=2;assert(flow_memory()==14);
    song.playing=1;ambr.step=0;amb_auto_tick();
    assert(flow.opening && !flow.pending);
    ambr.step=(flow.opening-1)*16;amb_auto_tick();
    assert(flow.pending && !flow.serial);
    flow_boundary();assert(flow.serial==1);
    for(unsigned n=0;n<96;n++){
        flow_boundary();flow_boundary();
        assert(auto_walk.due>=ambr.step+128 && auto_walk.due<=ambr.step+256);
        ambr.step=auto_walk.due;amb_auto_tick();
        assert(flow.pending);flow_boundary();
        assert(flow.serial==n+2);
    }
    amb_walk_clock(WALK_BARS,0);ambr.step+=1024;amb_auto_tick();
    assert(!flow.pending && !auto_walk.armed);
    ambr.view=0;turn(EN_ALGO,2);assert(travel.wanted==2);
    song.playing=0;
    puts("Flow opening, legacy memory, deadlines, pause and manual turn PASS");
}
static void check_live_swaps(void)
{
    const unsigned bass=1;
    amb_fixture_scene(1);ambr.view=0;bono_mix_scope(BONO_SOUNDS);
    turn(EN_ALGO,4);amb_prepare();
    assert(amb.layer[bass].patch==0 && amb.layer[bass].level==110);
    assert(trk[bass].p[P_LEVEL]==92);
    turn(EN_ALGO,-4);amb_prepare();
    assert(amb.layer[bass].patch==12 && trk[bass].p[P_LEVEL]==110);
    amb_patch(bass,3,0);amb_prepare();
    assert(trk[bass].p[P_LEVEL]==92 && amb.layer[bass].level==110);
    ambr.view=3;ambr.slot=6;amb_save();
    amb_fixture_scene(0);amb_prepare();assert(trk[bass].p[P_LEVEL]==76);
    assert(amb_read_slot(6)>0);amb_install(&amb_pending);amb_prepare();
    assert(trk[bass].p[P_LEVEL]==92 && amb.layer[bass].level==110);
    ambr.view=0;turn(EN_ALGO,4);turn(EN_ALGO,-4);amb_prepare();
    assert(trk[bass].p[P_LEVEL]==92);
    amb.layer[bass].level=0;amb_prepare();assert(!trk[bass].p[P_LEVEL]);
    amb.layer[bass].level=110;
    amb_patch(bass,3,BONO_DUB_FELT);amb_prepare();
    assert(trk[bass].p[P_LEVEL]==110 && !amb_controls.swap[bass]);

    /* A song saved by the previous build has no swap settings. */
    amb_controls.groove_shift[bass]=4;
    ambr.view=3;ambr.slot=3;amb_save();
    assert(amb_save_bytes==sizeof(amb_piece_t)+180 && amb_saved_song.compact.schema==14);
    amb_patch(bass,3,0);
    assert(amb_controls.swap[bass]==BONO_SUB_TRIM && amb_read_slot(3)>0);
    amb_install(&amb_pending);amb_prepare();
    assert(!amb_controls.swap[bass] && trk[bass].p[P_LEVEL]==110);
    assert(amb_controls.groove_shift[bass]==4);

    amb_fixture_scene(3);ambr.view=1;ambr.page=1;ambr.edit_layer=0;ambr.bank=0;
    turn(EN_ALGO,1);turn(EN_SELECT,1);
    assert(amb.layer[0].patch==0 && !amb_controls.swap[0]);
    press(B_HOME);assert(amb.layer[0].patch==0 && !amb_controls.swap[0]);
    ambr.view=1;ambr.page=1;ambr.edit_layer=0;
    turn(EN_ALGO,1);turn(EN_SELECT,1);press(B_REC);
    assert(amb.layer[0].patch==BONO_SPARSE_TICKS && amb_controls.swap[0]==BONO_KIT_FILL);
    struct bono_bar_reader reader;
    for(unsigned bar=0;bar<64;bar++){
        bono_reader_open(&reader,0,13,bar);
        unsigned bank,printed=0,hits=0;int event;
        while((event=bono_reader_next(&reader,65535,bar,&bank))>=0){
            unsigned code=bono_gesture(event).code;
            printed+=code==124;hits+=code>=128;
        }
        assert(reader.printed==(bar%4!=3));
        if(bar<12)assert(bar%4==3?(hits && !printed):(printed && !hits));
    }
    ambr.view=3;ambr.slot=7;amb_save();amb_fixture_scene(0);
    assert(!amb_controls.swap[0] && amb_read_slot(7)>0);
    amb_install(&amb_pending);assert(amb_controls.swap[0]==BONO_KIT_FILL);
    ambr.view=1;ambr.page=1;ambr.edit_layer=0;ambr.bank=0;
    turn(EN_SELECT,-1);bono_reader_open(&reader,0,13,0);assert(!reader.printed);
    turn(EN_SELECT,1);bono_reader_open(&reader,0,13,0);assert(reader.printed);
    amb_controls.groove[0]=1;bono_reader_open(&reader,0,1,0);
    assert(!bono_lanes[4*reader.bank[0]].sliced);
    puts("Bass handoff, fourth-bar fill, kit replacement and old-song recall PASS");
}

static void check_role_travel(void)
{
    for(unsigned scene=0;scene<AMB_SCENE_COUNT;scene++){
        if(scene==4)continue;
        amb_fixture_scene(scene);
        ambr.view=0;
        unsigned changes=0,returns=0;
        for(unsigned bar=0;bar<128;bar++){
            ambr.step=bar*16;
            role_serial++;
            unsigned before[4];
            for(unsigned k=0;k<4;k++)before[k]=amb.layer[k].role;
            amb_change_role();
            unsigned events=0;
            for(unsigned k=0;k<4;k++){
                const amb_layer_t *base=&amb_reset_piece.layer[k];
                const amb_layer_t *live=&amb.layer[k];
                if(!base->generated || amb_controls.groove[k]==BONO_GRID || base->role==3 || base->role==4){
                    assert(live->role==base->role && live->patch==base->patch);
                    assert(live->generated==base->generated);
                }
                if(live->role!=before[k]){
                    events++;
                    returns+=live->role==base->role;
                }
                ambr.handoff[k]=ambr.fade_slot[k]=0;
            }
            assert(events<=1 && amb_valid(&amb));
            changes+=events;
        }
        assert(changes>=2 && changes<=32 && returns);
    }
    amb_fixture_scene(0);
    ensemble_stop_mask=12;
    for(unsigned i=1;i<=12;i++){
        ambr.step=i*64;
        role_serial++;
        amb_change_role();
        for(unsigned k=0;k<4;k++)assert(amb.layer[k].role==amb_reset_piece.layer[k].role);
    }
    ensemble_stop_mask=0;

    /* A guest borrows a phrase, never the player's controls. Only allow
     * the third voice to change so it can be edited during the visit. */
    amb_fixture_scene(0);
    ambr.view=0;
    amb_walk_clock(WALK_BARS,1);
    amb.layer[3].reserved=0xab;
    amb.layer_eq[2][0]=7;
    amb.grain[2][0]=12;
    amb_layer_t saved=amb.layer[2];
    ambr.step=64;
    amb_change_role();
    assert(bono_mix.guest==3 && amb.layer[2].role!=saved.role);
    assert(amb.layer_eq[2][0]==7 && amb.grain[2][0]==12);
    amb.layer[2].level=42;
    amb.layer[2].density=49;
    ambr.step=112;
    amb_change_role();
    assert(bono_mix.guest==3);
    ambr.step=128;
    amb.layer[3].reserved=0xaf;
    amb_change_role();
    assert(bono_mix.guest==3);
    amb.layer[3].reserved=0xab;
    amb_change_role();
    assert(!bono_mix.guest && amb.layer[2].role==saved.role && amb.layer[2].patch==saved.patch);
    assert(amb.layer[2].level==42 && amb.layer[2].density==49);
    assert(amb.layer_eq[2][0]==7 && amb.grain[2][0]==12);
    ambr.step=192;
    amb_change_role();
    assert(bono_mix.guest==3);
    amb_walk_clock(WALK_BARS,0);
    assert(!bono_mix.guest);
    amb_fixture_scene(0);
    ambr.view=0;
    amb.layer[3].reserved=0xab;
    amb.layer[2].generated=0;
    amb_change_role();
    assert(!bono_mix.guest);
    amb.layer[2].generated=1;
    amb.layer[2].mode=AMB_ARP;
    amb_change_role();
    assert(!bono_mix.guest);
    puts("Layer types: rhythm anchors, return, clocks, mix, edits and locks PASS");
}

static void check_nocturnes(void)
{
    static const uint8_t parts[][4]={
        {BONO_MEZZO,BONO_ARIA,31,BONO_GRID},{BONO_ARIA,BONO_BLUE,BONO_GRID,32},
        {1,BONO_MOON,BONO_MOON_ACID,32},{BONO_IDEA,BONO_BLUE,BONO_GRID,32},{2,BONO_OCHRE,BONO_GRID,32}
    };
    for(unsigned i=0;i<NELEM(parts);i++){
        amb_fixture_scene(BONO_LANTERN+i);
        for(int pass=0;pass<2;pass++){
            assert(amb_valid(&amb));
            for(int j=0;j<2;j++){
                assert(amb.layer[2+j].patch==parts[i][j]);
                assert(bono_source(2+j)==parts[i][2+j]);
            }
            if(i==0){
                assert(amb.layer[1].patch==BONO_MOON && bono_source(1)==32);
                assert(amb.layer[1].base[P_TRANS]==-12);
                assert(amb.layer[3].notes[14]==66);
            }
            if(i==3){
                unsigned syncopated=0;
                assert(bono_source(0)==29);
                for(unsigned bar=0;bar<96;bar++){
                    struct bono_bar_reader r;
                    bono_reader_open(&r,0,29,bar);
                    unsigned bank,quarters=0;
                    int e;
                    while((e=bono_reader_next(&r,65535,bar,&bank))>=0){
                        if(bono_gesture(e).code!=128+36)continue;
                        if(bono_phase[e]%16384)syncopated++;
                        else quarters++;
                    }
                    assert(quarters<4);
                }
                assert(syncopated>96);
            }
            if(i==4){
                const amb_layer_t *cornet=amb.layer+2;
                static const uint8_t line[16]={0,0,79,77,0,75,74,0,0,0,70,0,72,0,0,0};
                assert(bono_source(0)==21 && cornet->role==7 && cornet->speed==3);
                assert(cornet->base[P_GLIDE]==25 && cornet->base[P_GLMODE]==1);
                assert(!memcmp(cornet->notes,line,sizeof line) && cornet->velocity[12]==92);
                assert(amb.layer[3].base[P_ATK]==61 && amb.layer[3].base[P_REL]==92);
            }
            if(i==2)assert(amb.layer[1].patch==BONO_OCHRE && acid_active(2));
            if(i<2){
                assert(bono_opera(amb.layer+2));
                assert(amb_param_hint(amb.layer+2,P_E1)==H_opera_swell);
            }
            if(pass)break;
            ambr.view=3;ambr.slot=16+i;ambr.overwrite=1;amb_save();
            amb_fixture_scene(0);
            assert(amb_recall(16+i));
        }
    }
    amb_fixture_scene(BONO_BLANK);
    for(unsigned k=0;k<4;k++)for(unsigned p=BONO_BLUE;p<=BONO_ARIA;p++){
        amb_patch(k,0,p);
        assert(amb_valid(&amb) && amb.layer[k].patch==p);
        assert(bono_opera(&amb.layer[k]) || bono_solar(&amb.layer[k]));
    }
    puts("Five nocturnes, saved grooves and six Pad sounds on every layer PASS");
}

static void check_tides(void)
{
    assert(AMB_SCENE_COUNT==15);
    amb_fixture_scene(BONO_COUNTERWEIGHT);
    ambr.view=3;ambr.slot=2;ambr.overwrite=1;amb_save();
    assert(amb_saved_song.compact.groove[2]==17);
    assert(amb_read_slot(2)>0 && amb_pending_song.compact.groove[2]==BONO_GRID);
    assert(bono_wire_source(16)==16 && bono_wire_source(0)==0);
    for(unsigned n=0;n<2;n++){
        unsigned first=17+4*n;
        amb_fixture_scene(7+n);
        assert(amb.global[G_BPM]==(n?135:128));
        for(unsigned k=0;k<4;k++){
            assert(bono_source(k)==first+k && bono_part(k)==k);
            unsigned attacks=0, bars=bono_lanes[first-1+k].bars;
            for(unsigned bar=0;bar<bars;bar++){
                assert(bono_phrase_bar(k,first+k,bar)==bar);
                struct bono_bar_reader r;bono_reader_open(&r,k,first+k,bar);
                unsigned b;int i;
                while((i=bono_reader_next(&r,65535,bar,&b))>=0){
                    assert(b==4+n); attacks+=bono_gesture(i).code>=128;
                }
            }
            assert(attacks>4 && bars==96);
            assert(flow.opening==96 && amb_walk_value(1)==8 && amb_walk_value(2)==16);
            for(unsigned bar=96;bar<4096;bar++){
                unsigned pick=bono_phrase_bar(k,first+k,bar);
                assert(pick<bars && (pick&7)==(bar&7));
                assert(bono_cell_index(bono_lanes[first-1+k].offset+pick)+1<NELEM(bono_bar_lo));
            }
            for(unsigned section=1;section<=2;section++){
                amb_controls.section[k]=section;
                assert(bono_phrase_bar(k,first+k,7)==(section==1?35:55));
            }
            amb_controls.section[k]=0;
            for(unsigned s=0;s<=40;s++){
                amb_controls.groove_shift[k]=s;
                for(unsigned bar=0;bar<64;bar++)(void)bono_score_hits(k,first+k,bar);
            }
            amb_controls.groove_shift[k]=0;
        }
        ambr.view=3;ambr.slot=2;ambr.overwrite=1;amb_save();
        for(unsigned k=0;k<4;k++)assert(amb_saved_song.compact.groove[k]==first+k+1);
        amb_fixture_scene(0);assert(amb_read_slot(2)>0);amb_install(&amb_pending);
        for(unsigned k=0;k<4;k++)assert(bono_source(k)==first+k);
    }
    amb_fixture_scene(BONO_GLASS_BUOY);
    ambr.view=1;ambr.page=4;ambr.edit_layer=0;ambr.target=1;ambr.bank=0;
    turn(EN_PRESET,4);
    assert(bono_source(0)==21 && bono_source(1)==18 && amb.layer[0].patch==5);
    bono_time.bar=0;assert(bono_capture(0) && amb.layer[0].drums[0]==0x0441);
    puts("Both new banks, 4096 bars, crossover, capture and 0.1 grid slots PASS");
}

#ifndef BONO_TEST_MAIN
#define BONO_TEST_MAIN main
#endif
int BONO_TEST_MAIN(int argc,char **argv)
{
    memset(amb_nor,255,sizeof amb_nor);
    ui_power_on();amb_init();fm6_init();
    assert(!strcmp(amb_scene_text(0),"Silt Return"));
    for(unsigned scene=0;scene<AMB_SCENE_COUNT;scene++){
        amb_fixture_scene(scene);
        assert(amb_valid(&amb));
        assert(amb_next_piece(scene,1)==(scene+1)%AMB_SCENE_COUNT);
    }
    amb_fixture_scene(BONO_COUNTERWEIGHT);
    assert(amb_sound_locks()==2 && amb_controls.groove[2]==BONO_GRID);
    assert(amb.layer[2].drums[0]==0x0101 && amb.layer[2].drums[1]==0x1010);
    amb_fixture_scene(BONO_GHOST_SIDING);
    assert(amb.global[G_BPM]==128 && amb.layer[1].patch==BONO_SPARSE_TICKS);
    assert(amb.layer[2].patch==BONO_WOOD_SUB && amb.layer[2].notes[14]==46);
    for(unsigned k=0;k<4;k++)assert(amb_controls.groove_shift[k]==13);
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
    if(argc<3){check_role_travel();check_travel_handoff();check_sound_fit();check_flow_clock();check_groove_first();check_live_swaps();check_palette();check_travel_phrases();check_algorithm_travel();check_continuation();check_interplay();check_scored_attacks();check_grid_and_slices();check_deep_travel();check_nocturnes();check_tides();puts("ALGORITHM scope, staged phrase borrowing, return home, grid travel, locks, save/recall, Interplay and 4096-bar continuation PASS");return 0;}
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
