/* SPDX-License-Identifier: GPL-3.0-only */
#define BONO_TEST_MAIN bono_suite
#include "bono_test.c"
#undef main
static void home_part(unsigned k)
{
    ambr.view=0;ambr.target=k+1;ambr.edit_layer=k;
    ambr.piece_preview=255;
}
static void open_scene(unsigned s)
{
    if(song.playing){seq_stop();amb_render(256);}
    amb_fixture_scene(s);amb_render(FS/2);
    for(unsigned k=0;k<4;k++)assert(!ride[k].kind);
}
int main(void)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();fm6_init();
    for(unsigned s=0;s<=BONO_GLASS_BUOY+1;s++){
        open_scene(s);
        amb_piece_t saved=amb;
        amb_song_controls_t ctrl=amb_controls;
        for(unsigned k=0;k<4;k++){
            home_part(k);
            unsigned p=ride_kind(k);
            assert(p && (amb.layer[k].role==4)==(p==1 || p==R_CUT) && (amb.layer[k].role==3)==(p==2));
            if(s<4 || s>=BONO_GLASS_BUOY)assert(p==(s==3 && !k?R_CUT:k+1));
            for(unsigned i=0;i<4;i++){
                char label[24],value[30];amb_knob_value(i,label,value);
                assert(!strcmp(label,ride_labels[p-1][i]));
                assert(amb_knob_card(&amb.layer[k],i)==H_bono_ride+(p-1)*4+i);
                assert(ride_hold(k,p,i)?!strcmp(value,"Hold"):!strcmp(value,i==3?"Ready":"0") || (p==2 && i==1 && !strcmp(value,"Off")));
                amb_knob(i,4);
                if(i==3)assert(!ride[k].next);
                else if(!ride_hold(k,p,i))assert(ride[k].v[i]==4);
                amb_knob(i,-4);
            }
        }
        assert(!memcmp(&saved,&amb,sizeof amb) && !memcmp(&ctrl,&amb_controls,sizeof ctrl));
        seq_start();amb_render(FS/3);
        for(unsigned k=0;k<4;k++){
            home_part(k);amb_knob(0,3);amb_knob(1,3);amb_knob(2,3);amb_knob(3,1);
            if(!ride_hold(k,ride_kind(k),3))assert(ride[k].next==1);
        }
        while(bono_time.bar<1)amb_render(CTL);
        amb_render(CTL*2);
        for(unsigned k=0;k<4;k++)if(!ride_hold(k,ride_kind(k),3))assert(ride[k].shot==1);
        while(bono_time.bar<2)amb_render(CTL);
        amb_render(CTL*2);
        for(unsigned k=0;k<4;k++)assert(!ride[k].shot && !ride[k].next);
        home_part(3);amb_knob(3,-1);seq_stop();amb_render(CTL*4);
        assert(!ride[3].shot && !ride[3].next);
    }
    puts("Factory roles, knobs, help, written controls, one-bar gestures and recall PASS");
    open_scene(BONO_BLANK);
    for(unsigned k=0;k<4;k++){
        home_part(k);
        for(unsigned role=0;role<8;role++){
            amb_patch(k,role,0);amb_controls.groove[k]=0;
            unsigned kind=ride_kind(k);
            assert(role==6?!kind:role==4?kind==1:role==3?kind==2:role==1||role==5?kind==4:kind>=3);
        }
        amb_patch(k,3,11);assert(!ride_kind(k));
    }
    puts("Custom role assignments on all four layers and specialist bypass PASS");
    open_scene(BONO_GLASS_BUOY);
    /* The actual attack path must preserve both kick velocities and the
     * first chord as a whole. Rests and lower answers share note-offs. */
    unsigned key=36;
    ride_turn(0,R_KIT,0,-4);
    assert(ride_hit(0,&key,114)==114);
    key=42;assert(!ride_hit(0,&key,70));
    amb.layer[3].reserved=0xa1;
    assert(ride_hold(0,R_KIT,1) && ride_hold(0,R_KIT,3));
    assert(ride_hit(0,&key,70)>0);
    amb.layer[3].reserved=0;
    ride_turn(2,R_REPLY,0,3);
    unsigned key2=55;ride_phase=8192;
    assert(ride_hit(2,&key2,60)==96 && ride_hit(2,&key2,60)==96);
    ride_phase=24576;assert(ride_hit(2,&key2,60)==24);
    ride_turn(1,R_SUB,1,4);
    ride[1].hits=0x120;ride[1].shot=1;
    key=40;ride_phase=5*4096;assert(ride_hit(1,&key,75) && key==40);
    ride_phase=8*4096;assert(ride_hit(1,&key,75) && key==52);
    int level=trk[1].p[P_LEVEL]=80;ride_kick=0;ride_mix(1,trk+1);
    assert(trk[1].p[P_LEVEL]==level);
    ride_kick=4096;ride_mix(1,trk+1);assert(trk[1].p[P_LEVEL]==15);
    amb.layer[3].reserved=0xa2;
    assert(ride_hold(1,R_SUB,0) && ride_hold(1,R_SUB,2) && ride_hold(1,R_SUB,3) && !ride_hold(1,R_SUB,1));
    amb.layer[3].reserved=0;amb.layer[1].generated=0;
    assert(ride_hold(1,R_SUB,0) && ride_hold(1,R_SUB,2) && ride_hold(1,R_SUB,3));
    puts("Accents, kick, protected notes, last pitch and kick-only duck PASS");

    open_scene(BONO_GLASS_BUOY);
    ride_turn(0,R_KIT,0,4);
    bono_time.boundary=1;bono_time.bar=20;ride_clock(0,0);
    assert(ride[0].hits && ride[0].extras && !(ride[0].hits&ride[0].extras));
    amb.layer[0].base[P_MUTE]=1;assert(!ride_allowed(0,320));
    amb.layer[0].base[P_MUTE]=0;ensemble_stop_mask|=1;assert(!ride_allowed(0,320));
    ensemble_stop_mask=0;amb_controls.layer_thinning[0]=100;assert(!ride_allowed(0,320));
    amb_controls.layer_thinning[0]=0;
    amb_controls.motion[0]=0;assert(ride_hold(0,R_KIT,3));
    amb_controls.motion[0]=45;amb_controls.groove[0]=BONO_GRID;
    assert(ride_hold(0,R_KIT,1));
    amb_controls.walk[5]|=4;assert(ride_hold(0,R_KIT,3));
    puts("Scored gaps, mute, stop, density, Motion and grid protection PASS");

    open_scene(BONO_GLASS_BUOY);
    /* Push is confined to the upper kit lanes in all six scores. */
    unsigned early=0,late=0;
    for(unsigned g=1;g<BONO_GRID;g+=4){
        for(unsigned bar=0;bar<24;bar++){
            struct bono_bar_reader r;
            bono_reader_open(&r,0,g,bar);
            for(;r.next[0]<r.end[0];r.next[0]++){
                unsigned i=r.next[0],at=bono_phase[i],code=bono_gesture(i).code;
                r.push=4;unsigned a=ride_due(&r,0);
                r.push=-4;unsigned b=ride_due(&r,0);
                assert(a<=at && b>=at);
                if(code<128 || bono_drum_lane(code&127)<2)assert(a==at && b==at);
                early+=a<at;late+=b>at;
            }
        }
    }
    assert(early>20 && late>20);
    puts("Push advances and delays upper hits only across all six scores PASS");
    /* Exercise repeated positions, forward motion and backwards seeks. */
    for(unsigned side=0;side<2;side++){
        const uint8_t *pcm=side?bono_pcm_6:bono_pcm_5;
        struct bono_pair cache={0};
        for(unsigned i=0;i<32768;i++){
            unsigned pos=(i%8192)*(side?829:3159);
            unsigned at=pos>>12;
            int a=bono_pcm_at(pcm,at),b=bono_pcm_at(pcm,at+1);
            int expected=a+((b-a)*(int)(pos&4095)>>12);
            assert(bono_read_linear(pcm,pos,&cache)==expected);
        }
    }
    puts("Stereo break interpolation matches uncached reads PASS");
}
