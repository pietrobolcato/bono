/* SPDX-License-Identifier: GPL-3.0-only
 * Break Grid. Publish the loudest fresh attack in each sixteenth of the bar.
 * No audio storage, allocation, FFT, or lookahead. The display takes one
 * snapshot for both strips. The analyser never writes to the mix. */
typedef struct {
    uint32_t step;
    uint16_t frac;
    uint8_t high,pad,tile[16][2];
} grid_frame_t;
static volatile grid_frame_t grid_live;
static uint8_t grid_active;
static __attribute__((noinline)) void grid_audio(const int32_t *out,unsigned n)
{
    static struct {
        int lp[3];
        unsigned sum[4],prior[4],ref[4],env[4],count;
    } g;
    /* The display can hold the last frame on pause. On entry, do not
     * reuse attacks or filter levels from an earlier song or view. */
    if(grid_active!=1+ambr.zen_port){
        memset(&g,0,sizeof g);
        grid_live=(grid_frame_t){0};
        grid_active=1+ambr.zen_port;
        for(unsigned k=0;k<4;k++)port_light[k]=0;
    }
    /* 11 kHz envelope follower. Split lows, low mids, mids and the high
     * residual. Read the actual stereo master, including break slices. */
    unsigned pos=bono_bar_fraction(bono_time.phase);
    unsigned step=bono_time.bar*16+(pos>>12),slot=step&15;
    if(step!=grid_live.step){
        grid_live.tile[slot][0]=0;
        grid_live.tile[slot][1]=0;
        grid_live.step=step;
    }
    grid_live.frac=pos&4095;
    /* The 15% boot ceiling is quadratic. Give the Port analyser up to
     * four stops of exposure before the filters, so quiet transients
     * survive integer rounding at the output. Never touch the samples. */
    unsigned gain=song.master_q12;
    unsigned exposure=ambr.zen_port && !fx_usb_fixed?
        (gain<160?16:gain<320?8:gain<640?4:gain<1280?2:1):1;
    for(unsigned j=0;j<n;j+=4){
        int x=((out[2*j]+out[2*j+1])>>1)*(int)exposure;
        int a=g.lp[0]+((x-g.lp[0])>>4);
        int b=g.lp[1]+((x-g.lp[1])*5>>5);
        int c=g.lp[2]+((x-g.lp[2])*3>>2);
        g.lp[0]=a;g.lp[1]=b;g.lp[2]=c;
        g.sum[0]+=__builtin_abs(a);g.sum[1]+=__builtin_abs(b-a);
        g.sum[2]+=__builtin_abs(c-b);g.sum[3]+=__builtin_abs(x-c);
    }
    if((g.count+=n)<896)return;
    g.count=0;
    static const uint8_t decay[]={216,226,234,192};
    unsigned best=0,kind=0;
    for(unsigned k=0;k<4;k++){
        unsigned x=g.sum[k]>>8;
        g.sum[k]=0;
        unsigned ref=g.ref[k]-(g.ref[k]>>7);
        if(x>ref)ref=x;
        g.ref[k]=ref;
        unsigned h=g.env[k]*decay[k]>>8;
        if(x>g.prior[k] && x>16){
            unsigned amp=(x-g.prior[k])*280/(ref+20)+x*115/(ref+20);
            if(amp>h)h=amp>255?255:amp;
        }
        g.prior[k]=x;g.env[k]=h;
        if(h>best){best=h;kind=k;}
    }
    if(best>grid_live.tile[slot][1]){
        grid_live.tile[slot][0]=kind;
        grid_live.tile[slot][1]=best;
    }
    grid_live.high=g.env[3];
    /* The LCD can miss a short rim hit between frames. Hold the
     * attack across one refresh and let it fall over about 200 ms. */
    if(ambr.zen_port)for(unsigned k=0;k<4;k++){
        int peak=(int)port_light[k]-24;
        port_light[k]=peak>(int)g.env[k]?peak:(int)g.env[k];
    }
}
static grid_frame_t grid_snapshot(void){return grid_live;}
