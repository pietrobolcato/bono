/* SPDX-License-Identifier: GPL-3.0-only */
/* Two short overlapping read heads per layer. Read-only, random-access PCM. */
struct bono_pair {unsigned next; int a,b;};
struct bono_head {uint32_t pos,inc,left,age;unsigned gain;struct bono_pair mid,side;};
static struct bono_head bono_heads[4][2];
static int bono_playing_break(unsigned k)
{return k<4 && (bono_heads[k][0].left || bono_heads[k][1].left);}
static int bono_side[4][CTL];
static int *bono_stereo_side(unsigned k){return bono_side[k];}
static void bono_slice_start(unsigned k,unsigned start,unsigned half_steps,int pitch,unsigned gain)
{
    if(deck.roll&(1u<<k))return;
    static const uint16_t rates[]={3866,4096,4340,4598}; /* -1 .. +2 semitones */
    struct bono_head *h=bono_heads[k];
    unsigned fade=FS*3/1000;
    h[1]=h[0];
    if(h[1].left>fade)h[1].left=fade;
    /* (64+start) sixteenths into the original 152 BPM print. The PCM starts
     * at floor(64*44100*15/152), so account for the fractional first sample. */
    h[0].pos=(uint32_t)(((uint64_t)start*32000*15*4096)/152)+939;
    h[0].inc=(uint32_t)((uint32_t)rates[pitch+1]*32000u/FS);
    h[0].left=half_steps*(FS*15u)/(2u*(unsigned)amb.global[G_BPM])+fade;
    h[0].age=0;h[0].gain=gain;
}
/* The two heads overlap for 3 ms. A source sample can be used several
 * times at 44.1 kHz, especially in the quarter-rate stereo channel. Keep
 * the exact decoded endpoints with each head, including across a splice.
 * Zero is invalid since the index names the RIGHT interpolation point. */
static int bono_read_linear(const uint8_t *data,unsigned phase,struct bono_pair *p)
{
    unsigned at=phase>>12;
    if(p->next!=at+1){
        p->a=p->next && p->next==at?p->b:bono_pcm_at(data,at);
        p->b=bono_pcm_at(data,at+1);
        p->next=at+1;
    }
    return p->a+((p->b-p->a)*(int)(phase&4095)>>12);
}
static const int16_t bono_drive_table[]={
0,92,185,277,370,462,555,647,739,832,924,1016,
1109,1201,1293,1385,1477,1569,1661,1753,1845,1937,2028,2120,
2212,2303,2394,2486,2577,2668,2759,2850,2941,3032,3122,3213,
3303,3393,3483,3574,3663,3753,3843,3932,4022,4111,4200,4289,
4378,4466,4555,4643,4732,4820,4907,4995,5083,5170,5257,5344,
5431,5517,5604,5690,5776,5862,5948,6033,6118,6203,6288,6373,
6457,6542,6626,6709,6793,6876,6959,7042,7125,7207,7290,7372,
7453,7535,7616,7697,7778,7859,7939,8019,8099,8178,8257,8337,
8415,8494,8572,8650,8728,8805,8882,8959,9036,9112,9189,9264,
9340,9415,9490,9565,9640,9714,9788,9861,9935,10008,10080,10153,
10225,10297,10369,10440,10511,10582,10652,10722,10792,10862,10931,11000,
11069,11137,11205,11273,11341,11408,11475,11542,11608,11674,11740,11805,
11870,11935,11999,12064,12128,12191,12255,12318,12380,12443,12505,12567,
12628,12689,12750,12811,12871,12931,12991,13050,13109,13168,13226,13285,
13342,13400,13457,13514,13571,13627,13683,13739,13795,13850,13905,13959,
14014,14068,14121,14175,14228,14281,14333,14385,14437,14489,14540,14591,
14642,14693,14743,14793,14842,14892,14941,14989,15038,15086,15134,15182,
15229,15276,15323,15369,15415,15461,15507,15552,15598,15642,15687,15731,
15775,15819,15863,15906,15949,15991,16034,16076,16118,16160,16201,16242,
16283,16324,16364,16404,16444,16483,16523,16562,16601,16639,16677,16715,
16753,16791,16828,16865,16902,16939,16975,17011,17047,17083,17118,17153,
17188,17223,17257,17291,17325
};
static int bono_drive(int x)
{
    /* Table of the original print's tanh bus, including its mix gain. */
    unsigned a=x<0?-x:x,i=a>>5;
    if(i>=256)i=255;
    int y=bono_drive_table[i]+((bono_drive_table[i+1]-bono_drive_table[i])*(int)(a&31)>>5);
    return x<0?-y:y;
}
static __attribute__((noinline)) int bono_render_break(unsigned k,int *out,unsigned n)
{
    if(!bono_playing_break(k))return 0;
    const unsigned fade=FS*3/1000;
    for(unsigned i=0;i<n;i++){
        int mid=0,side=0;
        for(unsigned j=0;j<2;j++){
            struct bono_head *h=&bono_heads[k][j];
            if(!h->left)continue;
            if((h->pos>>12)+2>=(sizeof bono_pcm_5/4-1)*24){h->left=0;continue;}
            int m=bono_read_linear(bono_pcm_5,h->pos,&h->mid);
            int s=bono_read_linear(bono_pcm_6,h->pos>>2,&h->side);
            unsigned edge=h->age<fade?h->age:fade;
            if(h->left<edge)edge=h->left;
            unsigned gain=h->gain*edge*256/(100*fade);
            mid+=m*(int)gain>>8;side+=s*(int)gain>>8;
            h->pos+=h->inc;h->age++;h->left--;
        }
        int l=bono_drive(mid+side),r=bono_drive(mid-side);
        /* Compensation for the printed kick's original 86/127 layer gain. */
        out[i]+=(l+r)*11/4;
        bono_side[k][i]=(l-r)*11/4;
    }
    return 1;
}
