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
static void check_live_mix(void)
{
    /* A rejected fast pass must leave even the first channel untouched
     * when clipping is detected at the end of the second channel. */
    for(int side=-1;side<=1;side+=2){
        memset(&djf,0,sizeof djf);
        djf.mode=side;djf.w=4096;djf.cut=djf_cut(side*18);
        djf.k=djf_k(djf.cut,side>0);djf_coef(djf.a,djf.cut,djf.k);
        for(unsigned i=0;i<CTL;i++){
            mix_l[i]=383*(int)i-3300;mix_r[i]=820-250*(int)i;wet[i]=18;
        }
        mix_r[CTL-1]=DJF_MAX;
        assert(!djf_settled(CTL));
        for(unsigned i=0;i<4;i++)assert(!djf.ic[i]);
        for(unsigned i=0;i<CTL;i++){
            assert(mix_l[i]==383*(int)i-3300 && wet[i]==18);
            assert(mix_r[i]==(i==CTL-1?DJF_MAX:820-250*(int)i));
        }
        mix_r[CTL-1]=0;
        assert(djf_settled(CTL));
        assert(djf.ic[0] && djf.ic[2]);
        for(unsigned i=0;i<CTL;i++)assert(!wet[i]);
    }
    for(unsigned i=0;i<CTL;i++){
        mix_l[i]=i;mix_r[i]=3*i;
        c1_mix.l[i]=-5;c1_mix.r[i]=11;
        fx_sl[i]=12;fx_sr[i]=-23;fx_wet[i]=9;
        send_c[i]=23;send_d[i]=-17;send_r[i]=19;
        c1_mix.c[i]=14;c1_mix.d[i]=22;c1_mix.rv[i]=-3;
    }
    mc_return_mix(CTL);
    for(int i=0;i<CTL;i++){
        assert(wet[i]==9 && mix_l[i]==i+7 && mix_r[i]==3*i-12);
        assert(fxq_c[i]==37 && fxq_d[i]==5 && fxq_r[i]==16);
    }
    puts("Settled filter, saturation fallback and stereo return sums PASS");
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
    check_live_mix();
}
