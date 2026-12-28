/* SPDX-License-Identifier: GPL-3.0-only */
#define BONO_HARNESS_ONLY 1
#define AMB_TEST_PRODUCTION_LIBRARY 1
#define AMB_MAIN unused_amb_main
#include "amb_native_test.c"

static unsigned zen_image(void)
{
    amb_draw_zen();
    unsigned mark=0,hash=0;
    for(unsigned i=0;i<240*240;i++){
        if(i/240>=6 && i/240<17 && i%240>=7 && i%240<47)
            mark+=host_screen[i]==0xffff;
        hash=hash*33u+host_screen[i];
    }
    assert(mark>50);
    return hash;
}
int main(void)
{
    memset(amb_nor,255,sizeof amb_nor);
    ui_power_on();amb_init();fm6_init();
    fm1_in.buttons|=1u<<panel.btn[B_HOME];frame();press(B_ARP);
    fm1_in.buttons&=~(1u<<panel.btn[B_HOME]);frame();
    assert(ambr.zen && ambr.zen_port && !ambr.view);
    unsigned port=zen_image();
    song.playing=1;fm1_in.notes=1;amb_leds();
    for(unsigned i=0;i<FM1_NCOL;i++)
        assert(!(fm1_led[i] | fm1_led_dim[i] | fm1_led_breath[i] | fm1_led_mid[i] | fm1_led_hi[i]));
    song.playing=0;fm1_in.notes=0;
    press(B_SCL);assert(!ambr.zen_port && ambr.zen);
    grid_live=(grid_frame_t){.step=16};
    unsigned idle=zen_image();
    assert(port!=idle);
    grid_live.tile[0][1]=255;
    unsigned bass=zen_image();
    assert(bass!=idle);
    grid_live.frac=3800;
    assert(zen_image()!=bass);
    press(B_SCL);assert(ambr.zen_port && ambr.zen);
    press(B_HOME);assert(!ambr.zen);
    puts("Port and Grid wordmarks, dark panel, live tiles and exit PASS");
}
