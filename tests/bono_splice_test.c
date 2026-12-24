/* SPDX-License-Identifier: GPL-3.0-only
 * Host ROM with the production power-on path. Optional argument writes the
 * 2.4 s audition WAV, including the 700 ms after the display handoff. */
#define BONO_HARNESS_ONLY 1
#define AMB_TEST_PRODUCTION_LIBRARY 1
#include "amb_native_test.c"

static void check_pixels(void)
{
    static uint16_t last[240*240];
    for(unsigned theme=0;theme<4;theme++){
        settings.palette=theme==3?UI_BW_INDEX:UI_JIANT_INDEX;
        palette_set(settings.palette);favorites.factory[15][14]=theme%3;
        ui_prefs&=~PREF_ANIM_OFF;spl_anim=1;draw_splash();
        unsigned hash=2166136261u;
        for(unsigned frame=0;frame<=16;frame++){
            splash_write(frame*50);
            assert(tono_last_frame==frame*50);
            for(unsigned y=27;y<154;y++)for(unsigned x=31;x<209;x++)
                hash=(hash^swap16(host_screen[y*240+x]))*16777619u;
        }
        static const unsigned expected[]={0x4399b845u,0x92f5c591u,0xa26e59bau,0x241d6bf8u};
        assert(hash==expected[theme]);
        memcpy(last,host_screen,sizeof last);
        ui_prefs|=PREF_ANIM_OFF;draw_splash();splash_write(201);
        assert(!memcmp(last,host_screen,sizeof last));
    }
}
int main(int argc,char **argv)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();fm6_init();
    amb_master(850,1);kb_boot_hold=1;
    unsigned writes=amb_writes;
    amb_piece_t saved=amb;
    bono_splice_begin(0);bono_splice_end(0);
    assert(boot_cue_state==CUE_OFF && !memcmp(&amb,&saved,sizeof amb));
    bono_splice_begin(1);
    assert(boot_cue_state==CUE_PLAYING);
    FILE *file=argc>1?fopen(argv[1],"wb"):NULL;
    unsigned frames=FS*24/10,first=0;
    if(argc>1){assert(file);wav_hdr(file,frames);}
    for(unsigned pos=0;pos<frames;pos+=CTL){
        if(pos>=FS*17/10 && kb_boot_hold){
            assert(splice_next==24);bono_splice_end(1);kb_boot_hold=0;
            assert(boot_cue_state==CUE_TAIL);
            assert(!memcmp(&amb,&saved,sizeof amb));
        }
        int32_t out[2*CTL];mix_block(out,CTL);amb_output(out,CTL);
        for(unsigned i=0;i<CTL && pos+i<frames;i++){
            int l=out[2*i],r=out[2*i+1];
            if(!first && (abs(l)>3 || abs(r)>3))first=pos+i;
            assert(abs(l)<32767 && abs(r)<32767);
            if(file)wav_put(file,l,r);
        }
    }
    assert(first>=FS*48/1000 && first<FS*52/1000);
    if(file)assert(fclose(file)==0);
    seq_start();amb_render(CTL);
    assert(boot_cue_state==CUE_OFF && writes==amb_writes);
    check_pixels();
    puts("Splice / recovery, onset, all events, layer restore, cue bypass, 68 frames and motion off PASS");
}
