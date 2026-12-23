/* SPDX-License-Identifier: GPL-3.0-only */
#define BONO_TEST_MAIN bono_suite
#include "bono_test.c"
#undef main

static void play_scene(unsigned scene)
{
    if(song.playing){seq_stop();amb_render(256);}
    amb_fixture_scene(scene);ambr.view=ambr.target=0;
    for(unsigned i=0;i<32;i++)amb_prepare();
    amb_render(FS/2);seq_start();amb_render(128);
}
static void until_bar(unsigned bar)
{
    for(unsigned i=0;i<8*FS/CTL && bono_time.bar<bar;i++)amb_render(CTL);
    assert(bono_time.bar==bar);amb_render(CTL);
}
int main(void)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();fm6_init();
    play_scene(7);
    amb_piece_t original=amb;
    assert(!deck.floor && !deck.filter && !deck.throwing && !deck.fill);
    amb_knob(0,-99);amb_knob(1,99);amb_render(FS/12);
    assert(deck.floor==-16 && deck.filter==16 && djf.mode>0);
    assert(deck_gain(1,65536)==0 && deck_gain(2,65536)==65536);
    amb_knob(0,32);amb_knob(1,-32);amb_render(FS/12);
    assert(deck_gain(2,65536)==0 && deck_gain(0,65536)==65536 && djf.mode<0);
    amb_knob(0,-16);amb_knob(1,16);amb_render(FS/12);assert(!djf.mode);
    assert(!memcmp(&original,&amb,sizeof amb));
    puts("Floor, Filter, neutral bypass and song preservation PASS");
    for(int d=-1;d<=1;d+=2){
        amb_knob(2,d);unsigned taps=0;
        for(unsigned i=0;i<6*FS/CTL;i++){
            amb_render(CTL);
            if(deck.echo && deck.tap>taps)taps=deck.tap;
            if(deck.echo)assert(deck.capture==3 || deck.capture==4);
        }
        assert(taps==(d<0?3:8) && !deck.throwing);
    }
    puts("Only musical parts enter the short and dotted throws PASS");
    play_scene(7);amb_knob(3,-1);amb_render(FS*3/2);
    assert(deck.drop && deck_gain(0,65536)==0 && deck_gain(1,65536)==0 && deck_gain(2,65536)==65536);
    until_bar(1);assert(!deck.drop && !deck.fill);
    amb_knob(3,1);amb_render(FS*17/10);assert(deck.roll && deck.hits>=11);
    until_bar(2);assert(!deck.fill && !deck.roll && deck.hits==14);
    puts("Missing beat, 14-hit accelerating roll and exact bar return PASS");
    amb_knob(3,1);amb_knob(2,1);amb_render(FS/3);seq_stop();amb_render(256);
    assert(!deck.fill && !deck.throwing && !deck.roll && !deck.echo);
    amb_knob(0,10);amb_knob(1,-5);amb_fixture_scene(8);assert(!deck.floor && !deck.filter);
    play_scene(7);ambr.solo=2;
    amb_knob(3,1);amb_render(256);assert(!deck.roll && !deck.fill);
    ambr.solo=-1;
    for(unsigned k=0;k<4;k++)assert(amb_knob_card(&amb.layer[0],k)==H_bono_deck+k);
    puts("Stop, recall, empty kit PASS");
}
