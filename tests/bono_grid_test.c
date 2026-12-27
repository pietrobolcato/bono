/* SPDX-License-Identifier: GPL-3.0-only */
#define BONO_TEST_MAIN bono_suite
#include "bono_test.c"
#undef main
/* Optional stdin path compares the device's RGB565 output with the design at
 * identical per-step inputs. Input is step, fraction, high, then 16 (band,peak). */
int main(int argc,char**argv){
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();fm6_init();amb_fixture_scene(7);
    if(argc==2 && !strcmp(argv[1],"frames")){
        grid_frame_t f;
        while(fread(&f,sizeof f,1,stdin)){
            for(unsigned top=0;top<240;top+=120){
                cv_begin(240,120,0);cv_oy=-(int)top;
                grid_paint(&f,top);
                fwrite(cv_px,240*120*2,1,stdout);
            }
        }
        return 0;
    }
    assert(ambr.zen_train);
    fm1_in.buttons|=1u<<panel.btn[B_HOME];frame();press(B_ARP);
    fm1_in.buttons&=~(1u<<panel.btn[B_HOME]);frame();
    assert(ambr.zen && ambr.zen_train);
    press(B_SCL);assert(ambr.zen && !ambr.zen_train);
    /* Compare the whole output stream with and without the observer active. */
    int dry=argc==2 && !strcmp(argv[1],"dry");
    int pcm=dry || (argc==2 && !strcmp(argv[1],"wet"));
    if(dry)press(B_HOME);
    for(unsigned i=0;i<32;i++)amb_prepare();amb_render(FS/2);seq_start();
    int32_t out[2*CTL];unsigned seen=0,kind[4]={0};
    for(unsigned i=0;i<FS*20;i+=CTL){
        if(i%(CTL*3)==0)amb_auto_tick();
        mix_block(out,CTL);amb_output(out,CTL);
        if(pcm){fwrite(out,sizeof out,1,stdout);continue;}
        if(!(i%(CTL*64))){
            grid_frame_t f=grid_snapshot();
            assert(f.step>=seen);seen=f.step;
            unsigned j=seen%16;assert(f.tile[j][0]<4);
            if(f.tile[j][1]>=74)kind[f.tile[j][0]]++;
            if(argc==2 && !strcmp(argv[1],"stream"))fwrite(&f,sizeof f,1,stdout);
        }
    }
    if(pcm)return ferror(stdout)!=0;
    fprintf(stderr,"steps %u / bass %u arcs %u wedges %u hats %u\n",seen,kind[0],kind[1],kind[2],kind[3]);
    assert(seen>=168 && seen<=171);
    for(unsigned i=0;i<4;i++)assert(kind[i]);
    amb_draw_zen();
    press(B_SCL);assert(ambr.zen && ambr.zen_train);
    press(B_HOME);assert(!ambr.zen);
    return 0;
}
