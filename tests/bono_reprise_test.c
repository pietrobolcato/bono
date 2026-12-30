// SPDX-License-Identifier: GPL-3.0-only
#define BONO_TEST_MAIN bono_suite
#include "bono_test.c"
#undef main

/* Exercise downbeats independently of wall clock and the UI render loop. */
static void next_bar(unsigned b)
{
    ambr.step=16*b;
    if(!(b&1)){flow.queued=flow_forecast(1);flow.pending=1;}
    flow_boundary();
}
static void setup(unsigned scene)
{
    amb_fixture_scene(scene);ambr.view=0;ambr.solo=-1;
    flow.opening=0;
    amb_controls.walk[3]=8;amb_controls.walk[4]=21;amb_controls.walk[5]=2;
    amb_walk_clock(WALK_BARS,1);
}
static void repeat_test(unsigned seed,unsigned memory)
{
    setup(BONO_QUICKSILVER);
    amb.policy.seed=seed;
    amb_controls.walk[4]=4+memory;
    unsigned exits=0,returns=0,longest=0,leave=0;
    int was=1;
    for(unsigned b=0;b<2200;b++){
        next_bar(b);
        int home=acid_active(2);
        if(was && !home){
            assert(amb.layer[2].patch!=1 && amb_controls.groove[2]<BONO_GRID);
            if(!exits)assert(b>12 && b<160);
            leave=b;exits++;
        }else if(!was && home){
            assert(amb.layer[2].patch==1 && amb_controls.groove[2]==BONO_SILVER);
            assert(flow.now.phase==FLOW_RETURN);
            assert(b-leave>=48);
            if(b-leave>longest)longest=b-leave;
            returns++;
        }
        was=home;
    }
    assert(exits && (memory?returns>=2:!returns));
    printf("seed %u memory %u left %u returned %u longest %u bars\n",seed,memory,exits,returns,longest);
}
static unsigned plan(void)
{
    unsigned b=0;
    while(b<160 && !voices.fade)next_bar(b++);
    assert(voices.fade==4 && (b&1));
    return b;
}
static void guard_test(void)
{
    for(int scenario=0;scenario<16;scenario++){
        setup(BONO_QUICKSILVER);
        unsigned b=plan();
        switch(scenario){
        case 0:amb.layer[3].reserved=0xa4;break;
        case 1:amb_controls.motion[2]=0;break;
        case 2:amb.layer[2].base[P_MUTE]=1;break;
        case 3:amb.layer[2].level=0;break;
        case 4:ambr.solo=1;break;
        case 5:amb_controls.section[2]|=BONO_FOLLOW;break;
        case 6:amb_controls.walk[5]=BONO_GROOVE<<5;break;
        case 7:amb_controls.walk[5]=BONO_SOUNDS<<5;break;
        case 8:amb_controls.walk[3]=4;break;
        case 9:amb_walk_clock(WALK_BARS,0);break;
        case 10:flow_manual();break;
        case 11:ambr.view=1;ambr.edit_layer=2;break;
        case 12:flow_edit(2);break;
        case 13:amb.layer[2].generated=0;break;
        case 14:amb_controls.groove[2]=BONO_GRID;amb_controls.walk[5]|=4;break;
        case 15:bono_reset();break;
        }
        next_bar(b);
        assert(!voices.fade && !voices.away && !voices.rise && amb.layer[2].patch==1);
        ambr.view=0;ambr.solo=-1;
    }
}
static void takeover_test(void)
{
    setup(BONO_QUICKSILVER);
    unsigned b=plan();
    amb.layer[2].base[P_FCUT]=71;
    next_bar(b++);
    assert(voices.away==4 && !acid_active(2));
    unsigned g=amb_controls.groove[2],patch=amb.layer[2].patch;
    amb.layer[3].reserved=0xa4;
    for(;b<510;b++)next_bar(b);
    assert(voices.away==4 && amb_controls.groove[2]==g && amb.layer[2].patch==patch);
    amb.layer[3].reserved=0xa0;amb.layer[2].level=66;
    while(b<980 && voices.away)next_bar(b++);
    assert(acid_active(2) && amb.layer[2].base[P_FCUT]==71 && amb.layer[2].level==66);
    acid_line_t p=acid_current(2),h=acid_read(&amb_controls,2);
    assert(!memcmp(&p,&h,sizeof h));
    setup(BONO_QUICKSILVER);b=plan();next_bar(b++);
    assert(voices.away==4);
    amb_patch(2,0,BONO_TAPE_CHORD);
    assert(!(voices.own&4));
    for(;b<800;b++){next_bar(b);assert(!acid_active(2));}
    setup(BONO_QUICKSILVER);b=plan();next_bar(b);
    assert(voices.away==4);
    g=amb_controls.groove[2];patch=amb.layer[2].patch;
    ambr.view=3;ambr.slot=26;ambr.overwrite=1;amb_save();
    assert(amb_read_slot(26)>0);amb_install(&amb_pending);
    assert(!voices.own && !voices.away && amb_controls.groove[2]==g && amb.layer[2].patch==patch);
}
static void ensemble_test(void)
{
    for(unsigned j=0;j<4;j++){
        setup(BONO_LANTERN);
        amb.policy.seed=12349+871*j;
        unsigned out=0,back=0,old=0;
        for(unsigned b=0;b<2300;b++){
            next_bar(b);
            unsigned changed=old^voices.away;
            assert(!(changed&(changed-1)));
            out|=changed&voices.away;back|=changed&old;old=voices.away;
        }
        printf("ensemble %u out %u back %u\n",j,out,back);
        assert(out==14 && back==14);
    }
}
static void held_score_test(void)
{
    for(unsigned s=BONO_SILVER;s<=BONO_MOON_ACID;s++){
        setup(s==BONO_SILVER?BONO_QUICKSILVER:BONO_AFTER);
        amb.layer[3].reserved=0xa4;
        for(unsigned b=0;b<205;b++){
            ambr.step=b*16;
            if(b>=96)next_bar(b);
            amb_step();
            acid_line_t desired=acid_score(s,b),live=acid_current(2);
            assert(acid_active(2) && !memcmp(&desired,&live,sizeof live));
        }
    }
}
int main(void)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();fm6_init();
    repeat_test(1112493577,17);
    repeat_test(95,0);
    for(unsigned n=0;n<12;n++)repeat_test(519+n*317,20);
    guard_test();takeover_test();ensemble_test();held_score_test();
    puts("Reprise guards, manual takeover, slot recall and ensemble OK");
    return 0;
}
