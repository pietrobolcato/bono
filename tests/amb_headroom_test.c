/* SPDX-License-Identifier: GPL-3.0-only */
/* Deterministic fixed-point references for delay and steady mono lowpass.
 * With a filename also print a stereo fixture for before/after comparison. */
#define AMB_MAIN unused_amb_main
#define BONO_HARNESS_ONLY 1
#define AMB_TEST_PRODUCTION_LIBRARY 1
#include "amb_native_test.c"

int main(int argc,char **argv)
{
    /* Firmware libc must preserve the guard bytes and match a byte fill
     * for every start alignment, including partial stereo buffers. */
    uint32_t scratch[68];
    unsigned char *p=(unsigned char *)scratch;
    for(unsigned start=0;start<8;start++)
        for(unsigned n=0;n<=256;n++){
            int value=(int)(n*17+start)-128;
            memset(p,0x5a,sizeof scratch);
            assert(felucca_memset(p+start,value,n)==p+start);
            for(unsigned i=0;i<sizeof scratch;i++)
                assert(p[i]==(i>=start && i<start+n?(unsigned char)value:0x5a));
        }
    uint32_t seed=1;
    memset(amb_nor,255,sizeof amb_nor);
    ui_power_on(); amb_init(); amb_fixture_scene(0);
    if(argc>1){
        FILE *fp=fopen(argv[1],"wb");assert(fp);
        mc_host=1; amb_fixture_scene(argc>2?atoi(argv[2]):0);seq_start();
        for(unsigned i=0;i<FS*24;i+=CTL){
            int32_t out[CTL*2];
            mix_block(out,CTL);amb_output(out,CTL);
            assert(fwrite(out,sizeof out,1,fp)==1);
        }
        fclose(fp);
    }
    /* Unplugging the final modulation source releases the global FX
     * offsets immediately. Reinserting a source takes effect at once. */
    for(unsigned i=0;i<NTRK;i++)
        for(unsigned j=0;j<NMSLOT;j++)trk[i].p[P_M1SRC+j*3]=0;
    track_t *t=&trk[0];
    t->p[P_M1SRC]=MS_M1;t->p[P_M1DST]=MD_DFDBK;t->p[P_M1AMT]=64;
    macro_v[0]=127;macro_master();assert(gfx_off[MD_DFDBK-MD_DTIME]>0);
    t->p[P_M1SRC]=0;macro_master();
    for(unsigned i=0;i<8;i++)assert(!gfx_off[i]);
    assert(clip_eff==song.g[G_CLIP] && pnch_eff==song.g[G_PUNCH]);
    t->p[P_M1SRC]=MS_M1;macro_master();assert(gfx_off[MD_DFDBK-MD_DTIME]>0);
    t->p[P_M1SRC]=0;macro_master();
    t->engine=0;t->p[P_LD_FLT]=t->p[P_ED_FLT]=amb_second_cut[0]=0;
    tf_on[0]=1;
    int32_t a=tf_ic1[0]=0,b=tf_ic2[0]=0;
    for(unsigned j=0;j<4096;j++){
        int32_t h[HB_H],x[CTL],ref[CTL];int64_t y=0;
        tsvf_t c;t->p[P_FCUT]=j%127;t->p[P_FRES]=(j*71)&127;
        tsvf_coef(&c,t->p[P_FCUT]<<8,t->p[P_FRES]);
        for(unsigned i=0;i<CTL;i++){
            seed=seed*1664525u+1013904223u;
            x[i]=(int)(seed>>15)-65536;
            if(i<HB_H)h[i]=x[i];
            int v=x[i]-b,u=(c.a1*a+c.a2*v)>>13,w=b+((c.a2*a+c.a3*v)>>13);
            a=clamp(2*u-a,-150000,150000);b=clamp(2*w-b,-150000,150000);
            ref[i]=soft_knee(w,30000);
        }
        for(unsigned k=0;k<HB_N;k++)y+=(int64_t)HB_Q[k]*(h[HB_N-1-k]+h[HB_N+k]);
        assert(y==hb_sum(h));
        tf_run(t,x,CTL,FT_LP,TF_DRY,0,0,0,0,0);
        assert(!memcmp(ref,x,sizeof ref) && a==tf_ic1[0] && b==tf_ic2[0]);
    }
    puts("delay taps and lowpass output and state PASS");
    return 0;
}
