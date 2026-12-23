/* SPDX-License-Identifier: GPL-3.0-only */
/* Build like bono_flow_test.c. With a scene argument, render the complete
 * take and check the transition downbeats against the listening sessions. */
#define BONO_TEST_MAIN bono_suite
#include "bono_test.c"
#undef main

static void protection_test(void)
{
    amb_fixture_scene(7);ambr.view=0;
    assert(space_enabled() && space_eligible()==15);
    flow.explore=1;assert(!space_enabled());flow.explore=0;
    flow.pick=1;assert(!space_enabled());flow.pick=0;
    flow.pending=2;assert(!space_enabled());flow.pending=0;
    ambr.solo=1;assert(!space_enabled());ambr.solo=-1;
    amb_pending_ready=1;assert(!space_enabled());amb_pending_ready=0;
    recall_bar=1;assert(!space_enabled());recall_bar=0;
    amb_walk_clock(WALK_SECONDS,1);assert(!space_enabled());
    amb_walk_clock(WALK_BARS,0);assert(!space_enabled());
    amb_walk_clock(WALK_BARS,1);
    bono_mix_scope(BONO_GROOVE);assert(!space_enabled());
    bono_mix_scope(BONO_SOUNDS-BONO_GROOVE);assert(!space_enabled());
    bono_mix_scope(BONO_BOTH-BONO_SOUNDS);assert(space_enabled());
    amb_controls.walk[3]=4;assert(!space_enabled());amb_controls.walk[3]=8;
    amb.layer[3].reserved=0xa1;
    amb_controls.section[1]=BONO_FOLLOW;
    amb_controls.groove[2]=BONO_GRID;
    amb.layer[3].generated=0;
    assert(!space_eligible());
    amb_fixture_scene(7);ambr.view=0;
    amb_controls.section[0]=1;amb_controls.section[1]=2;
    amb_controls.motion[2]=0;flow_edit(3);
    assert(!space_eligible());
    puts("Clocks, scope, locks, edits, written parts, Follow, solo, recall and Explore PASS");
}

/* The zero-input shortcut is only valid for an empty filter. A note
 * that has just ended must still feed the shared effects as it decays. */
static void channel_test(void)
{
    int32_t pre[CTL]={0},out[CTL]={0},z[2]={0};
    space.mode=SPACE_KIT;space.alpha=16384;
    space.wet=space.next=32768;
    space_channel(z,out,pre,CTL);
    assert(!z[0] && !z[1] && !out[0]);
    out[CTL-1]=1024;
    space_channel(z,out,pre,CTL);
    assert(out[CTL-1]==256);
    memset(out,0,sizeof out);
    space_channel(z,out,pre,CTL);
    assert(out[0]==256 && out[1]==192);
    space.mode=SPACE_REST;
    space.next=0;
    for(unsigned i=0;i<CTL;i++){pre[i]=123;out[i]=123+1024;}
    space_channel(z,out,pre,CTL);
    for(unsigned i=0;i<CTL;i++)assert(out[i]==123+(int)i*1024/CTL);
    memset(&space,0,sizeof space);
    puts("Empty channels, filter decay and a full-depth return ramp PASS");
}

static void bus_test(void)
{
    amb_fixture_scene(7);ambr.view=0;
    amb_piece_t saved=amb;
    space.mode=SPACE_SUB;space.goal=4;space.mask=2;space.routed=1; /* mixer has a live bus mask */
    bono_time.bar=4;
    space_shape(0);space_shape(0);
    assert(space.next==32768 && space.wet==32768);
    int32_t *buses[2][5]={{mix_l,mix_r,send_c,send_d,send_r},
                          {c1_mix.l,c1_mix.r,c1_mix.c,c1_mix.d,c1_mix.rv}};
    for(mc_host_cpu=0;mc_host_cpu<2;mc_host_cpu++)for(unsigned k=0;k<2;k++){
        int32_t **bus=buses[mc_host_cpu];
        for(unsigned j=0;j<5;j++)for(unsigned i=0;i<CTL;i++)bus[j][i]=300;
        space_bus(k,CTL,0);
        for(unsigned j=0;j<5;j++)for(unsigned i=0;i<CTL;i++)bus[j][i]+=i%2?-800:800;
        space_bus(k,CTL,1);
        for(unsigned j=0;j<5;j++)for(unsigned i=0;i<CTL;i++)
            assert(bus[j][i]==300+(k?0:i%2?-800:800));
    }
    mc_host_cpu=0;
    assert(!memcmp(&amb,&saved,sizeof saved));
    ambr.view=2;ambr.page=7;timing_tab=1;
    flow_knob(3,-1);
    assert(!space_enabled());
    space_shape(0);
    assert(space.next && space.next<space.wet);
    for(unsigned i=0;i<36;i++)space_shape(0);
    assert(!space.mode && !space.mask && !space.wet);
    flow_knob(3,1);assert(space_enabled());
    space.goal=123;space.last=SPACE_SUB;space.mode=SPACE_CHORD;space.mask=1;
    bono_reset();assert(!space.last && !space.mode && !space.goal && !space.mask);
    puts("Stereo and sends isolated, save intact, Auto FX cancel and transport reset PASS");
}

static void check_take(unsigned scene)
{
    static const unsigned glass[]={3405,4402,5521,6966,8923,0};
    static const unsigned sluice[]={2603,5685,7682,9403,0};
    static const unsigned slip[]={2363,4204,6481,8086,9483,11162,0};
    const unsigned *expected=scene==7?glass:scene==8?sluice:scene==3?slip:NULL;
    if(scene==4)custom_session();else amb_fixture_scene(scene);
    ambr.view=0;
    for(unsigned i=0;i<32;i++)amb_prepare();
    amb_render(FS/2);seq_start();
    unsigned last=0,peak=0;
    for(unsigned i=0;i<1800*FS;i+=CTL){
        if(!(i%(CTL*3)))amb_auto_tick();
        int32_t out[CTL*2];
        mix_block(out,CTL);amb_output(out,CTL);
        if(space.goal!=last && space.mode){
            printf("%u bar %u mode %u tracks %x\n",scene,space.goal,space.mode,space.mask);
            assert(!last || space.goal-last>=96);
            if(expected)assert(*expected++==10*space.goal+space.mode);
            last=space.goal;
            peak=0;
        }
        if(space.mode && (unsigned)space.next>peak)peak=space.next;
        if(expected && !space.mode && peak){
            /* Catch a fade accidentally cancelled when Flow queues the next
             * stop. The high pass reaches 88 percent, the others full wet. */
            assert(peak>=28835);
            peak=0;
        }
    }
    if(expected)assert(*expected==0 && !peak);
}

int main(int argc,char **argv)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();fm6_init();
    unsigned hash=17;
    for(unsigned i=0;i<4972;i++)hash=hash*31u+bono_phase[i];
    assert(hash==0x490c7799u);
    if(argc>1){mc_host=argc>2;check_take(atoi(argv[1]));}
    else {protection_test();channel_test();bus_test();}
    puts("Bono space tests passed");
    return 0;
}
