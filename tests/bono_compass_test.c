/* SPDX-License-Identifier: GPL-3.0-only */
#define BONO_TEST_MAIN bono_suite
#include "bono_test.c"
#undef main

static void open_explore(void)
{
    unsigned bit=1u<<panel.btn[B_HOME];
    fm1_in.buttons|=bit;host_pressed|=bit;frame();
    turn(EN_ALGO,1);turn(EN_ALGO,2);
    fm1_in.buttons&=~bit;host_released|=bit;frame();
    assert(flow_page() && flow.explore==FLOW_LIVE && !flow.pick);
}
static void test_motion(void)
{
    uint8_t a[18]={0},b[18]={0};
    compass_motion.valid=0;
    a[4]=20;a[13]=80;
    compass_smooth(a,4,0xfffffff0u);
    b[3]=20;b[12]=80;b[4]=220;b[13]=80;
    compass_smooth(b,3,0xfffffff8u);
    assert(b[3]==20 && b[12]==80 && b[4]==20);
    b[4]=220;compass_smooth(b,3,392);
    assert(b[4]==120 && compass_motion.moving);
    b[4]=40;compass_smooth(b,3,400);
    assert(b[4]==120);
    b[4]=40;compass_smooth(b,3,1200);
    assert(!compass_motion.moving && b[4]==40);
}
int main(void)
{
    test_motion();
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();fm6_init();
    amb_fixture_scene(7);ambr.view=0;ambr.target=0;
    flow_point_t before[5];
    for(int i=0;i<=4;i++)before[i]=flow_forecast(i);
    open_explore();assert(space_enabled() && !amb_rec_action() && amb_help_pages(0)==3);
    press(B_REC);assert(!flow.serial);
    turn(EN_K1,-18);turn(EN_K2,16);
    assert(flow.explore==FLOW_AIM && flow.aim.x==-8 && flow.aim.y==8);
    assert(!space_enabled() && amb_rec_action());
    turn(EN_ALGO,-2);turn(EN_SELECT,1);turn(EN_K4,-1);
    for(int i=0;i<=4;i++){
        flow_point_t p=flow_forecast(i);assert(!memcmp(&p,before+i,sizeof p));
    }
    assert(!flow.pick && flow.explore==FLOW_AIM && amb_walk_value(0));
    press(B_HOME);assert(!flow.explore && !ambr.view && !flow.serial);
    press(B_GLO);open_explore();press(B_HOME);assert(flow_page() && !flow.explore);
    unsigned opening=flow.opening;
    assert(opening);
    song.playing=1;open_explore();turn(EN_K2,4);press(B_REC);
    assert(flow.pending==2);
    press(B_HOME);assert(!flow.pending && flow.opening==opening && !flow.serial);
    song.playing=0;
    turn(EN_SELECT,3);assert(flow.pick==3 && amb_help_pages(0)==1);
    press(B_HOME);assert(flow_page() && !flow.pick && !flow.serial);
    turn(EN_ALGO,2);press(B_REC);
    assert(!flow.pick && flow.serial==1 && !memcmp(&flow.now,before+2,sizeof flow.now));
    open_explore();song.playing=1;
    turn(EN_K1,-18);turn(EN_K2,18);press(B_REC);
    assert(flow.pending==2 && !amb_rec_action());
    press(B_GLO);assert(!flow.pending && flow_page() && !flow.explore && flow.serial==1);
    open_explore();turn(EN_K1,-18);turn(EN_K2,18);press(B_REC);
    flow_boundary();assert(flow.serial==2 && flow_moving() && flow.now.x==-8 && flow.now.y==8);
    turn(EN_K1,2);assert(flow.explore==FLOW_LIVE);
    flow_boundary();flow_boundary();assert(!flow_moving());
    turn(EN_K1,3);assert(flow.explore==FLOW_AIM && flow.aim.x==-5);
    press(B_GLO);assert(flow_page() && !flow.explore);
    puts("Bono compass easing, retarget, timer wrap, same-route preview, return, queue, cancel, handoff and re-aim PASS");
    return 0;
}
