/* SPDX-License-Identifier: GPL-3.0-only
 * 240px proof. Match the design's hash, not the musical random generator.
 * All squared radii are calculated once per tile in Q16 pixel units. */
static unsigned grid_hash(unsigned i,unsigned n)
{
    unsigned x=i*0x45d9f3bu ^ n*0x1b873593u;
    x=(x^(x>>15))*0x2c1b3c6du;
    x=(x^(x>>12))*0x297a2d39u;
    return x^(x>>15);
}
static int grid_square(int a){return (int)(((uint64_t)(unsigned)a*a)>>20);}
static void grid_paint(const grid_frame_t *f,unsigned top)
{
    enum { INK,PAPER,RUST,BLUE,DIM,GOLD };
    static const uint32_t rgb[]={0x12191c,0xe1ddc6,0xf54a1a,0x7eaead,0x495152,0xffd788};
    static const uint8_t colors[]={RUST,PAPER,BLUE,PAPER},spacing[]={7,10,14,5};
    /* exp(-1.1t) at whole ticks and increments of 1/64, Q20. */
    static const unsigned decay[]={1048576,349041,116186,38675,12874,4285,1426,475,158,53,18,6,2,1,0,0};
    static const unsigned dy[]={1048576,1030708,1013144,995879,978909,962227,945830,929713,913870,898297,882990,867943,853153,838614,824324,810277,796469,782897,769556,756442,743552,730881,718426,706184,694150,682321,670694,659265,648031,636988,626133,615464,604976,594667,584533,574572,564781,555157,545697,536398,527257,518272,509441,500759,492226,483838,475593,467489,459523,451692,443995,436429,428992,421682,414496,407433,400490,393665,386957,380363,373881,367510,361248,355092,349041};
    int b=f->step,frac=f->frac;
    for(unsigned j=top?8:0;j<(top?16:8);j++){
        int age=(b-j)&15,peak=f->tile[j][1],k=f->tile[j][0];
        int q=frac>>6,env=dy[q]+(((int)dy[q+1]-(int)dy[q])*(frac&63)>>6);
        unsigned w=(unsigned)((uint64_t)env*decay[age]>>20)*peak/255;
        unsigned r=grid_hash(j,14+((b-age)>>5))>>30,a=grid_hash(j,4)>>30;
        int x=6+j%4*57,y=6+j/4*57-top;
        int front=colors[k],back=INK,alt=grid_hash(j,28)>>31?RUST:PAPER;
        if(!r){back=front;front=INK;alt=k?RUST:PAPER;}
        if(peak<74){front=DIM;back=INK;}
        int size=655360+(peak*851968+127)/255+((w*5+8)>>4);
        int s=(age*4096+frac)*77/100;
        int shift=s<4096?16-(((((s*s)>>8)*(12288-2*s))+(1<<23))>>24):0;
        /* smoothstep, Q12 cubed to a 0..16 shift */
        int outer=grid_square(size),hole=grid_square(size*39/100);
        int lo=grid_square(size+131072),hi=grid_square(size+262144);
        int arc=grid_square(3604480+(w*3>>4)),cut=grid_square(1638400-peak*655360/255);
        int freq=spacing[a],width=(freq*(5610+peak*43)+25499)/25500;
        int delta=r==0?1:r==1?240:r==2?-1:-240;
        int down=r==0?240:r==1?-1:r==2?-240:1;
        int base=(y+(r>=2?55:0))*240+x+((r==1||r==2)?55:0);
        for(int v=0;v<56;v++){
            int idx=base+v*down,dy2=2*v-55;
            int stripe=(shift+(a==1?0:v))%freq;
            for(int u=0;u<56;u++,idx+=delta){
                int dx=2*u-55,d=(dx*dx+dy2*dy2)<<10,c=back;
                if(!k){
                    if(d<outer)c=front;
                    if((a&1)&&d<hole)c=back;
                    if(!a&&d>lo&&d<hi)c=front;
                    if(a==2&&zen_abs(dy2)<4)c=back;
                }else if(k==1){
                    int l=4*((u+shift)*(u+shift)+v*v);
                    if((((l<<10)<arc)||(l==12100&&peak))&&(l<<10)>cut)c=front;
                    if((a&1)&&l<4*39*39&&l>4*35*35)c=back;
                    if(a==2&&d<(144<<10))c=alt;
                }else if(k==2){
                    if((u+shift>v)!=(a==2))c=front;
                    if(a!=1&&v>29+shift&&u>29)c=alt;
                    if(a==3&&u+v<26)c=back;
                }else{
                    if(stripe<width&&u>2&&v>2&&v<53&&u<53)c=front;
                    if(++stripe>=freq)stripe=0;
                }
                cv_px[idx]=!age&&v<2?GOLD:c;
            }
        }
    }
    if(f->high>=92)for(int i=0;i<3;i++){
        int y=9+((int)(grid_hash(b,i)>>16)*215+32768)/65536;
        int off=(((int)(grid_hash(i,b)>>16)-32768)*f->high*22/255+32768)>>16;
        int start=(y-(int)top)*240+20,end=start+200+240*(i+1);
        if(start<0)start=0;
        if(end>28800)end=28800;
        if(off>0)for(int j=start;j<end;j++)cv_px[j]=j+off<28800?cv_px[j+off]:0;
        else if(off)for(int j=end-1;j>=start;j--)cv_px[j]=j+off>=0?cv_px[j+off]:0;
    }
    if(top){
        int len=(227*((b&15)*4096+frac)+32768)>>16;
        for(int j=0;j<len;j++)cv_px[116*240+6+j]=RUST;
    }
    /* Paper grain is registered to the screen, after the horizontal cuts.
     * Convert the six sub-levels to the display's wire order once per strip. */
    uint16_t pal[6][6];
    for(int c=0;c<6;c++)for(int i=0;i<6;i++){
        unsigned v=rgb[c]+(i-3)*65793;
        unsigned r=v>>16;
        pal[c][i]=swap16(RGB(r>255?255:r,(v>>8)&255,v&255));
    }
    for(unsigned j=0;j<28800;j++){
        unsigned d=((grid_hash(j+top*240,849)>>8)*6)>>24;
        cv_px[j]=pal[cv_px[j]][d];
    }
}
