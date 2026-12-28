/* SPDX-License-Identifier: GPL-3.0-only
 * Port of Echoes. One 240-square indexed negative in the normal panel
 * scratch area. Develop it in strips in front of the image, so both halves
 * see the same transport, camera and four-band exposure. No extra framebuffer.
 */
enum { PORT_ROWS=24, PORT_SIZE=240*240 };
_Static_assert(2*CV_MAX>=PORT_SIZE+2*240*PORT_ROWS+2048,"Port colour table and transfer strip");
#define PORT_PIX ((uint8_t *)cv_px+240*PORT_ROWS*2)
#define PORT_PAL (cv_px+240*PORT_ROWS+PORT_SIZE/2)
enum {
    P_NIGHT,P_IRON,P_INK,P_STEEL,P_DECK,P_WALL,P_ROOF,P_EDGE,
    P_SHADOW,P_TOWER,P_BRICK,P_SHADE,P_VENT,P_SMOKE,P_GLASS,P_COLD,
    P_PLUM,P_FAR,P_HILL,P_CITY,P_RUST,P_RED,P_AMBER,P_HULL,
    P_ROSE,P_COPPER,P_TAN,P_SUN,P_CREAM,P_FIRE,P_LAMP,P_WHITE,
    P_DARK,P_LOCK,P_PANEL,P_JOINT,P_BEAM,P_PIPE,P_JADE,P_MINT,
    P_TIDE,P_SURF,P_WAKE,P_FOAM,P_SKY,P_WATER=P_SKY+48,P_WAVE=P_WATER+32,
    P_FLASH=P_WAVE+32,P_GOLD=P_FLASH+16,P_AQUA=P_GOLD+16,
    P_FOG=P_AQUA+16, P_RAIL=248,P_WINDOW,P_BULB,P_REFLECT,P_RIM
};
#define PC(c) RGB(0x##c>>16,(0x##c>>8)&255,0x##c&255)
static const uint16_t port_paint[]={
    PC(070e18),PC(101926),PC(080f19),PC(263342),PC(312735),PC(212432),PC(3c3442),PC(594048),
    PC(15192b),PC(142436),PC(261c2e),PC(392739),PC(585262),PC(84776f),PC(514352),PC(719394),
    PC(463849),PC(664357),PC(895862),PC(272231),PC(653e32),PC(893628),PC(e25c2f),PC(a4563b),
    PC(d38a5b),PC(bf8771),PC(e8b58d),PC(ffbc69),PC(ffdc91),PC(ff4c21),PC(ffebc9),PC(fff7e4),
    PC(081727),PC(152836),PC(1b313f),PC(39505b),PC(40718c),PC(2f777b),PC(499698),PC(61ebd5),
    PC(0b3443),PC(2b7f89),PC(7ebeba),PC(a6e0d3)
};
_Static_assert(P_FOG+NELEM(port_paint)<=P_RAIL && P_RIM<256,"mist palette");
typedef struct {int x,y;} port_xy_t;
static struct {
    unsigned seed;
    int t,beat,slide,kind,cam,flip,weather,energy[4];
    int travel,kick,chord,rim;
    int h,f,sn,cs,x,amp,phase,d,base,grade;
} lens;
static int prand(unsigned a,unsigned b){return grid_hash(a,lens.seed^b)>>24;}
static int pwave(int t,int scale){return (SINE[t&1023]*scale)>>15;}
static void pbox(int x,int y,int w,int h,int c)
{
    if(x>=240 || y>=240 || w<=0 || x+w<=0 || y+h<=0)return;
    if(x<0){w+=x;x=0;}
    if(y<0){h+=y;y=0;}
    if(x+w>240)w=240-x;
    if(y+h>240)h=240-y;
    for(;h>0;h--,y++)memset(PORT_PIX+y*240+x,c,w);
}
static void pline(int x,int y,int u,int v,int c)
{
    int dx=u-x,dy=v-y,len=zen_abs(dx);
    if((x<0 && u<0)||(x>=240 && u>=240)||(y<0 && v<0)||(y>=240 && v>=240))return;
    if(zen_abs(dy)>len)len=zen_abs(dy);
    if(!len)len=1;
    dx=dx*1024/len;dy=dy*1024/len;x=x*1024+512;y=y*1024+512;
    for(;len>=0;len--,x+=dx,y+=dy)
        if((unsigned)x<240*1024 && (unsigned)y<240*1024)PORT_PIX[(y>>10)*240+(x>>10)]=c;
}
/* The horizontal edges of a projected plane remain level (no roll). */
static void pspan(int x,int u,int y,int a,int b,int v,int c)
{
    if(y==v)return;
    if(y>v){int temp=x;x=a;a=temp;temp=u;u=b;b=temp;temp=y;y=v;v=temp;}
    if(y>=240 || v<=0 || (x>=240 && a>=240) || (u<=0 && b<=0))return;
    int l=(a-x)*1024/(v-y),r=(b-u)*1024/(v-y);
    x=x*1024+512;u=u*1024+512;
    if(y<0){x-=l*y;u-=r*y;y=0;}
    if(v>240)v=240;
    for(;y<v;y++,x+=l,u+=r){
        int left=x<0?0:x>>10,right=u>240*1024?240:u>>10;
        if(right>left)memset(PORT_PIX+y*240+left,c,right-left);
    }
}
static void pglow(int x,int y,int r,int col)
{
    if(x+r<0 || y+r<0 || x-r>=240 || y-r>=240)return;
    r=clamp(r,2,36);
    for(int j=-r;j<=r;j++)if((unsigned)(y+j)<240)
        for(int i=-r;i<=r;i++)if((unsigned)(x+i)<240){
            int d=r*r-i*i-j*j;
            if(d>0){
                uint8_t *q=PORT_PIX+(y+j)*240+x+i;
                int power=15*d/(r*r);
                if(power>4 && (*q<=P_HILL || (*q>=P_DARK && *q<P_JADE) || *q>=P_SKY)){
                    int v=power*power*power/384;
                    if(*q>=P_SKY && *q<P_FLASH && power<15)*q+=v;
                    else if(*q<P_SKY || power==15)*q=col+v+(power==15?5:0);
                }
            }
        }
    pbox(x,y,1,1,P_WHITE);
}
static void pcolour(int i,unsigned c)
{
    /* Four sublevels of grain registered to the film, not the frame. */
    for(unsigned j=0;j<4;j++){
        unsigned mask=(j==0?0x821:j<3?0x20:0);
        PORT_PAL[4*i+j]=swap16(c-((c&0x1f) && (c>>11) && (c&0x7e0)?mask:0));
    }
}
static unsigned pmix(unsigned a,unsigned b,int pct)
{
    unsigned m=0xf81f;
    /* Red and blue have only six guard bits between them. */
    pct=pct*32/100;
    return ((((a&m)*(32-pct)+(b&m)*pct)/32)&m) |
        ((((a&2016)*(32-pct)+(b&2016)*pct)/32)&2016);
}
/* Give the bass, pitched replies and treble separate light sources.
 * Keep the scenery and the sky at their natural exposure. */
static void port_lamps(void)
{
    int cold=lens.kind==PORT_VAULT;
    pcolour(P_RAIL,pmix(cold?PC(357c84):PC(573c3d),cold?PC(affffb):PC(ffbe68),lens.kick));
    pcolour(P_WINDOW,pmix(PC(816052),PC(fff0ba),18+lens.chord*82/100));
    pcolour(P_BULB,pmix(PC(457d83),PC(d2fff2),lens.chord));
    pcolour(P_REFLECT,pmix(PC(644234),PC(ff984c),lens.kick));
    pcolour(P_RIM,pmix(PC(586977),PC(abfffb),lens.rim));
}
static void psky(int h,int side)
{
    int k=lens.kind,t=lens.t;
    int sea=k==PORT_SEA,bridge=k==PORT_BRIDGE,vault=k==PORT_VAULT;
    int fog=lens.weather && !vault;
    unsigned haze=lens.weather==1?PC(94aaa3):lens.weather==2?PC(969eae):PC(b48864);
    for(unsigned i=0;i<NELEM(port_paint);i++){
        unsigned c=port_paint[i];
        if(fog && i>=P_STEEL && i<P_RUST){
            int depth=i==P_CITY?61:i==P_FAR?94:i==P_PLUM?77:i>=P_SMOKE?36:17;
            c=pmix(c,haze,depth);
        }
        pcolour(i,c);
        if(fog)pcolour(P_FOG+i,pmix(c,haze,65));
    }
    for(int i=0;i<16;i++){
        if(fog){
            pcolour(P_SKY+i,pmix(PC(101e2b),haze,9+i*2));
            pcolour(P_SKY+16+i,pmix(PC(101e2b),haze,41+i*2));
            pcolour(P_SKY+32+i,pmix(PC(101e2b),haze,73+i));
        }else{
            pcolour(P_SKY+i,pmix(PC(0a1226),PC(292945),i*6));
            pcolour(P_SKY+16+i,pmix(PC(292945),PC(79445b),i*6));
            pcolour(P_SKY+32+i,pmix(PC(79445b),PC(ff9b65),i*6));
        }
        pcolour(P_FLASH+i,pmix(PC(673e4b),PC(ffdc91),i*4+lens.chord/3));
        pcolour(P_GOLD+i,pmix(PC(201c27),i<12?PC(e75c31):PC(ffa956),i*(40+3*lens.kick/5)/15));
        pcolour(P_AQUA+i,pmix(PC(14202d),PC(82fff1),i*(48+lens.chord/2)/15));
    }
    for(int i=0;i<32;i++){
        unsigned a=sea?PC(0b3443):bridge?PC(212a41):vault?PC(081727):PC(171724);
        unsigned b=sea?PC(638687):bridge?PC(b45e54):vault?PC(254052):PC(392739);
        if(side){a=PC(082034);b=PC(485567);}
        if(fog)b=haze;
        unsigned c=pmix(a,b,i*27/10);
        pcolour(P_WATER+i,c);
        pcolour(P_WAVE+i,pmix(c,bridge?PC(efa17b):PC(579ca5),10+i/2+lens.kick/5));
    }
    if(h>0){
        for(int y=0;y<h;y++)pbox(0,y,240,1,vault?P_LOCK:P_SKY+47*y/h);
        if(!vault){
            if(!fog){
                int x=171+pwave(t/7,5),y=h-(side && k?87:50);
                for(int j=-31;j<=31;j++)for(int i=-31;i<=31;i++){
                    int r=i*i+j*j;
                    if(r<961 && (unsigned)(y+j)<240){
                        uint8_t *q=PORT_PIX+240*(y+j)+x+i;
                        if(r<=49)*q=P_LAMP;
                        else if(*q<P_SKY+38)*q+=1+(960-r)*(960-r)/130000;
                    }
                }
                for(int i=0;i<62;i++)pbox(prand(i,300)*240/256,prand(i,301)*h/410,1,1,i%3?P_VENT:P_SMOKE);
            }
            for(int i=0;i<22;i++){
                int y=h*(98+prand(i,21)/2)/256;
                pbox((prand(i,10)+256-t/160)%256-12,y,7+prand(i,8)/9,1,P_SKY+3+47*y/h);
            }
            for(int i=0;i<2;i++)for(int x=0;x<240;x+=2){
                int u=x+i*13+t/600;
                int height=14-i*7+pwave(7*u+lens.phase,6)+pwave(23*u,2);
                pbox(x,h-height,2,height,i?P_PLUM:P_FAR);
            }
            for(int i=0;i<44;i++){
                int x=i*6-6-(t/360)%6,y=h-2-prand(i,8)*(side?48:k?9:26)/256;
                pbox(x,y,6,h-y,P_CITY);
                if(i&1)pbox(x+1,y+2,1,1,P_AMBER);
                if(i%7==1){pbox(x+1,y-4,1,4,P_IRON);pbox(x+1,y-4,1,1,P_FIRE);}
            }
        }
    }
    for(int y=h>0?h:0;y<240;y++){
        int g=(y-h)*256/(240-h),level=clamp(31-g*39/256,0,31);
        pbox(0,y,240,1,P_WATER+level);
        if(!k)continue;
        for(int j=0;j<11;j++){
            unsigned r=grid_hash(y*11+j,lens.seed^32);
            int x=(r&255)-9+pwave(y*125+t,3);
            int w=1+((r>>9)&255)*(lens.cam==2?3:2+g/24)/256;
            int m=clamp(level+((r>>17)&15)-7+pwave(y*162+t,4),0,31);
            pbox(x,y,w,1,P_WAVE+m);
        }
        if(lens.cam!=2 && !vault){
            int x=120+lens.flip*47+pwave(lens.phase,16)+(prand(y,4)-128)*(g/9+9)/256+pwave(y*86+t,4);
            pbox(x,y,1+prand(y,777)/26,1,P_FLASH+((275-g)*prand(y,77)>>13));
        }
    }
}
/* Drift across the distant exposure before drawing the near bank. */
static void pmist(int h)
{
    if(!lens.weather || lens.kind==PORT_VAULT || h<0)return;
    for(int x=0;x<240;x++){
        int u=x+lens.t/7;
        int top=h-15+pwave(u*7+lens.phase,8)+pwave(u*22,2);
        for(int y=top<0?0:top;y<h+5;y++){
            /* Break up both edges using grain anchored to the film. */
            unsigned d=(x*53+y*109+x*y)&7;
            if(y-top<(int)d || h+5-y<(int)d/2)continue;
            uint8_t *q=PORT_PIX+240*y+x;
            if(*q<P_SKY)*q+=P_FOG;
            else if(*q<P_WAVE+32)*q=P_SKY+45;
        }
    }
}
/* Geometry in centimetres. Vertical pitch and the tangent to the railway
 * at the camera are shared by the train, sleepers, buildings and wires. */
static int pcurve(int z)
{
    return pwave(z*554/10000+lens.phase,lens.amp)+pwave(z*293/10000+437,250);
}
static int pdepth(int z,int u)
{
    int d=(z*lens.cs+u*lens.sn)>>10;
    return d<100?100:d;
}
/* Project the 15.5 m crane once. Measuring a short span between two
 * rounded pixels amplified sideways motion into ten-pixel height jumps. */
static int pcrane_height(int z)
{
    int d=pdepth(z,lens.h);
    return clamp((1550*lens.f+d/2)/d,15,175);
}
static port_xy_t proj(int x,int y,int z)
{
    int u=lens.h-y;
    int depth=pdepth(z,u);
    int offset=pcurve(lens.d+z)-lens.base-((lens.grade*z)>>12)+lens.x*z/(lens.cam==2?4900:lens.cam?2500:4200)-lens.x;
    return (port_xy_t){120+(offset+x)*lens.f/depth,120+((u*lens.cs-z*lens.sn)>>10)*lens.f/depth};
}
static void pbeam(int x,int w,int y,int z,int end,int c)
{
    port_xy_t a=proj(x,y,z),b=proj(x+w,y,z),u=proj(x,y,end),v=proj(x+w,y,end);
    pspan(a.x,b.x,a.y,u.x,v.x,u.y,c);
}
static void pface(int x,int w,int lo,int hi,int z,int c)
{
    port_xy_t a=proj(x,hi,z),b=proj(x+w,hi,z),u=proj(x,lo,z),v=proj(x+w,lo,z);
    pspan(a.x,b.x,a.y,u.x,v.x,u.y,c);
}
static void pray(port_xy_t a,port_xy_t b,int c){pline(a.x,a.y,b.x,b.y,c);}
static void plit(port_xy_t a,int r,int c){pglow(a.x,a.y,r,c);}
static void ptri(port_xy_t a,port_xy_t b,port_xy_t c,int col)
{
    if(a.y>b.y){port_xy_t f=a;a=b;b=f;}
    if(b.y>c.y){port_xy_t f=b;b=c;c=f;}
    if(a.y>b.y){port_xy_t f=a;a=b;b=f;}
    if(a.y==c.y)return;
    int x=a.x+(b.y-a.y)*(c.x-a.x)/(c.y-a.y),u=b.x;
    if(x>u){int f=x;x=u;u=f;}
    pspan(a.x,a.x,a.y,x,u,b.y,col);
    pspan(x,u,b.y,c.x,c.x,c.y,col);
}
static void pwall(int x,int y,int hi,int z,int end,int c)
{
    port_xy_t a=proj(x,y,z),b=proj(x,hi,z),u=proj(x,y,end),v=proj(x,hi,end);
    ptri(a,b,v,c);ptri(a,u,v,c);
}
static void pcar(int z,int rear)
{
    for(int s=-1;s<=1;s+=2){
        int x=s*146;
        pwall(x,33,298,z,z+820,P_RED);
        pwall(x,76,275,z,z+820,P_ROSE);
        pwall(x,121,255,z,z+820,P_CITY);
        for(int i=z+40;i<z+820;i+=129)pwall(x,155,232,i,i+100,P_WINDOW);
    }
    pbeam(-146,292,298,z,z+820,P_RUST);
    pbeam(-120,240,300,z+9,z+810,P_TAN);
    for(int j=z+120;j<z+820;j+=400){
        pbeam(-71,142,308,j,j+173,P_EDGE);
        for(int l=12;l<170;l+=30)pbeam(-57,114,310,j+l,j+l+15,P_ROSE);
    }
    pface(-148,296,18,298,z,P_CITY);
    pface(-144,288,51,287,z,P_AMBER);
    pface(-144,288,91,277,z,P_TAN);
    pface(-142,284,132,262,z,P_DECK);
    for(int s=-1;s<=1;s+=2){
        pface(67*s-50,96,148,245,z,P_GLASS);
        pface(67*s-43,81,224,233,z,P_WINDOW);
        pface(s*107-17,34,70,95,z,P_REFLECT);
        if(rear)plit(proj(s*107,82,z),11+lens.kick/6,P_GOLD);
    }
    if(rear){pface(-31,62,135,246,z,P_IRON);pface(-27,54,194,219,z,P_SUN);}
}
static void pboat(int z)
{
    pbeam(-207,414,56,z,z+870,P_HULL);
    port_xy_t a=proj(-246,30,z+800),b=proj(246,30,z+800),tip=proj(0,0,z+1300);
    pspan(a.x,b.x,a.y,tip.x,tip.x,tip.y,P_FOAM);
    pbeam(-176,352,111,z+100,z+660,P_TAN);
    pbeam(-110,220,250,z+280,z+615,P_CREAM);
    pface(-200,400,5,79,z,P_RUST);
    pface(-200,400,65,76,z,P_REFLECT);
    pbeam(-170,340,83,z+20,z+256,P_RUST);
    pface(-135,270,74,258,z+255,P_ROSE);
    pface(-122,244,138,237,z+252,P_IRON);
    for(int j=0;j<4;j++)pface(-110+j*59,45,154,224,z+250,P_WINDOW);
    pray(proj(0,180,z+400),proj(0,429,z+400),P_INK);
    pray(proj(-100,355,z+400),proj(100,355,z+400),P_INK);
    plit(proj(0,430,z+400),8,P_GOLD);
    for(int s=-1;s<=1;s+=2){
        pray(proj(s*196,104,z),proj(s*196,104,z+700),P_SUN);
        for(int j=z;j<z+600;j+=100)pray(proj(s*196,104,j),proj(s*196,41,j),P_CITY);
        plit(proj(s*168,57,z),6+lens.kick/7,s>0?P_AQUA:P_GOLD);
        for(int j=0;j<155;j++){
            int q=(prand(j,99)+lens.t*2/3)&255,u=z+75-q*7;
            if(u<18)continue;
            port_xy_t p=proj(s*(170+q*24/10+prand(j,158)*(60+q*14/10)/256),4,u);
            pbox(p.x,p.y,1+prand(j,27)/128,1,q+prand(j,31)>290?P_SURF:P_FOAM);
        }
    }
}
static void pcrane(int x,int y,int q,int s)
{
    int h=y-q*62/100,b=x+s*q*77/100,a=x-s*q*36/100,w=q/20+1;
    for(int i=-1;i<=1;i+=2){
        int u=x+i*q/5,v=x+i*q/9;
        pspan(u-w/2,u+w/2+1,y,v-w/2,v+w/2+1,h,P_IRON);
        pline(u,y-3,2*x-v,h,P_STEEL);pline(v,h,x,y-q,P_IRON);
        pbox(u-w,y-w,2*w,w,P_IRON);
    }
    int l=a<b?a:b;
    pbox(l,h-w,q*113/100,w+1,P_IRON);pbox(l,h-w,q*113/100,1,P_RUST);
    pbox(x-q/6,y-q/3,q/3,w,P_IRON);
    pbox(x-w/5,y-q,w/2+1,q*4/10,P_IRON);
    for(int i=0;i<=3;i++)pline(x,y-q,x+(b-x)*i/3,h,P_IRON);
    pline(x,y-q,a,h,P_IRON);pglow(x,y-q,w+3+lens.kick/14,P_GOLD);
    for(int i=0;i<13;i++)pline(l+i*q/12,h,l+(i+1)*q/12,h-w,P_EDGE);
    int u=x+s*q*43/100;
    pbox(u,h,1,q/5,P_IRON);pbox(u-w,h+q/5,2*w,w,P_RUST);
    pglow(b,h,4+lens.rim/10,P_GOLD);pglow(x+s*q/7,h+1,5,P_GOLD);
}
static void ptower(int z,int s,int id)
{
    int x=(500+prand(id,15)*300/256)*s,w=600+prand(id,19)*700/256;
    int h=400+prand(id,44)*(lens.cam==2?1400:2100)/256;
    port_xy_t a=proj(x,h,z),b=proj(x,0,z),e=proj(x,h,z+645),g=proj(x,0,z+645);
    if((e.x<0 && g.x<0 && a.x<0 && b.x<0)||(e.x>=240 && g.x>=240 && a.x>=240 && b.x>=240))return;
    /* The near corners and the roof share the same 6.45 m block. */
    int l=s<0?x-w:x;
    pwall(x,0,h,z,z+645,lens.weather && z>2800?P_CITY:P_SHADE);
    if(lens.cam==2 || h<lens.h){
        pbeam(l,w,h,z,z+645,P_ROOF);
        for(int j=z+75;j<z+570;j+=167){
            int left=x+(s>0?115:-290);
            pbeam(left,175,h+12,j,j+130,P_WALL);
            pbeam(left,175,h+30,j,j+98,P_VENT);
        }
        plit(proj(x+s*(w-100),h+50,z+100),4,P_GOLD);
    }
    pface(l,w,0,h,z,z>6500?P_PLUM:lens.weather && z>2800?P_CITY:P_SHADOW+prand(id,48)%4);
    for(int y=h-100,row=0;y>0;y-=190,row++){
        for(int i=0;i<5;i++){
            int r=prand(id*61+row*7+i,99);
            if(r<130)continue;
            int u=x+s*(i+1)*w/6;
            port_xy_t p=proj(u,y,z),v=proj(u+w/10,y-80,z);
            pbox(p.x,p.y,clamp(v.x-p.x,1,80),clamp(v.y-p.y,1,80),r>230?P_CREAM:r>194?P_COLD:P_EDGE);
        }
        if(z<5900)for(int i=0;i<4;i++){
            int r=prand(id*88+row*4+i,13),u=z+48+i*148;
            pwall(x,y-85,y,u,u+104,r>232?P_SUN:r>169?P_SMOKE:P_WALL);
        }
    }
    if(id%3==0)plit(proj(x,h-60,z),clamp(13000/(z>0?z:1),3,16),s<0?P_GOLD:P_AQUA);
}
static void pscene(void)
{
    int k=lens.kind,sea=k==PORT_SEA,bridge=k==PORT_BRIDGE,vault=k==PORT_VAULT;
    int cam=lens.cam,aerial=cam==2,fp=!cam,t=lens.t,slide=lens.slide;
    int swing=pwave(t*44/100+lens.phase,85),tail=aerial?1320:715+swing;
    lens.h=fp?(sea?250+pwave(t*3,11):217):aerial?(vault?1500:2600)+pwave(t/2,200):510+140*slide/256;
    int tilt=fp?17:aerial?(vault?134:135+28*slide/256):47;
    lens.sn=pwave(tilt,1024);lens.cs=pwave(tilt+256,1024);
    lens.f=fp?130:aerial?151:139;
    int horizon=120-lens.f*lens.sn/lens.cs;
    lens.x=lens.flip*(fp?12:aerial?900-1700*slide/256:315-480*slide/256);
    lens.amp=sea?480:bridge?110:vault?68:390;
    /* 85 cm per sixteenth. The sleeper grid follows transport even
     * through tempo changes. Let the launch sail at half that speed. */
    lens.d=(48+prand(91,11)%6*4)*340+(sea?lens.travel/2:lens.travel)-(fp?0:tail+(sea?800:3400));
    lens.base=pcurve(lens.d);lens.grade=(pcurve(lens.d+600)-lens.base)*4096/600;
    psky(horizon,0);
    if(vault && !aerial)pglow(120,horizon,25+lens.energy[2]/24,P_AQUA);
    int limit=aerial?-400:fp?128:174;
    for(int n=(lens.d+13500)/340;n>=(lens.d+limit)/340;n--){
        int start=n*340-lens.d,z=start<limit?limit:start,end=start+340;
        if(z>=end)continue;
        if(!aerial && start<=2380 && end>2380)pmist(horizon);
        if(vault && !aerial){
            pbeam(-560,1120,753,z,end,n%3?P_DARK:P_PANEL);
            for(int s=-1;s<=1;s+=2){
                for(int a=60;a<=230;a+=170)pray(proj(s*a,748,z),proj(s*a,748,end),P_BEAM);
                port_xy_t p=proj(s*550,0,z);
                pline(p.x,p.y,proj(s*550,770,z).x,proj(s*550,770,z).y,P_INK);
                for(int j=100;j<760;j+=210)pray(proj(s*550,j,z),proj(s*550,j,end),P_INK);
                if(!(n%3))pface(s*550-14,28,120,450,z,P_HULL);
            }
        }
        if(!sea){
            if(!vault)pbeam(-395,790,-32,z,end,P_IRON);
            pbeam(-218,436,-2,z,end,vault?P_PANEL:P_DECK);
            for(int j=0;j<4;j++){
                int u=start+j*85;
                if(u>=limit)pbeam(-140,280,0,u,u+18,P_SHADOW);
            }
            for(int s=-1;s<=1;s+=2){
                pbeam(86*s-10,20,8,z,end,P_RAIL);
                pray(proj(85*s,9,z),proj(85*s,9,end),vault?P_BULB:bridge?P_WINDOW:P_RIM);
                if(n%3){
                    pbeam(285*s-6,12,5,z,end-30,vault?P_RAIL:P_REFLECT);
                    pray(proj(285*s,5,z),proj(285*s,5,end-30),vault?P_RAIL:P_REFLECT);
                }
            }
        }
        if(!fp)for(int i=sea?0:3;i>=0;i--){
            int u=tail+i*860;
            if(u>=start && u<end){if(sea)pboat(u);else pcar(u,!i);}
        }
        if(start<=limit)continue;
        for(int s=-1;s<=1;s+=2){
            int id=n*2+(s>0);
            if(!k && !(n%2) && (z>=500 || aerial))ptower(z,s,id);
            if(sea){
                if(n%7==0 && z>600){
                    int x=(1000+prand(id,77)*1600/256)*s;
                    port_xy_t p=proj(x,0,z);
                    if(!aerial && (s<0 || !(n%21)))pcrane(p.x,p.y,pcrane_height(z),-s);
                    else{
                        pbeam(x-300,600,0,z,z+900,P_IRON);
                        for(int j=0;j<4;j++)pbeam(x-230,460,50,z+70+j*200,z+240+j*200,(j&1)?P_HULL:P_JOINT);
                        port_xy_t high=proj(x,600,z);
                        pray(p,high,P_IRON);plit(high,7,P_GOLD);
                    }
                    for(int j=0;j<12;j++)pbox(p.x+pwave(t+j*120,3),p.y+2*j,4,1,P_FLASH+11-j);
                }
                if(n%3==0 && z>200)plit(proj(s*580,28,z),clamp(17600/z,2,12),s>0?P_AQUA:P_GOLD);
                continue;
            }
            if(n%(vault?2:8)==0 && (z>310 || aerial)){
                int h=vault?710:bridge?1000:640,w=(bridge?465:vault?400:380)*s;
                port_xy_t high=proj(w,h,z),p=proj(w,h*62/100,z);
                pface(w-29,58,-50,h,z,P_IRON);
                if(s>0 && (!aerial || k)){
                    pface(-w,2*w,h-(aerial?27:49),h,z,P_IRON);
                    if(vault){
                        pface(-w*7/10,w*14/10,h-58,h-45,z,P_BULB);
                        pbeam(-w,2*w,h,z,z+32,P_JOINT);
                    }
                }
                if(vault){
                    pface(w-20,40,45,580,z,P_RAIL);
                    pray(proj(w,580,z),proj(w*61/100,h-40,z),P_MINT);
                }
                if(bridge){
                    pray(high,proj(w,0,z+1190),P_IRON);
                    if(z>1400)pray(high,proj(w,0,z-1190),P_IRON);
                    plit(high,7,P_GOLD);
                }
                plit(p,clamp(20000/(z+800)+lens.energy[1]/40,3,23),vault || s<0?P_AQUA:P_GOLD);
            }
            if(!(n%2) && z>220){
                port_xy_t p=proj(372*s,180,z);
                pray(p,proj(372*s,6,z),P_IRON);
                plit(p,clamp(13500/z,2,10)+lens.kick/9,P_GOLD);
            }
        }
    }
    if(fp && sea){
        int y=181+pwave(t*3,2);
        pspan(33,208,240,120,120,y,P_LOCK);pspan(45,196,240,120,120,y+5,P_HULL);
        for(int j=-1;j<=1;j+=2){
            pline(120,y-12,120+101*j,232,P_NIGHT);pline(120,y-11,120+101*j,233,P_COLD);
            for(int i=0;i<5;i++)pbox(120+j*19*i,y-12+i*12,1,15,P_INK);
        }
        pbox(113,209,14,10,P_RUST);pbox(112,207,16,4,P_COLD);
    }else if(fp){
        pspan(0,10,0,0,18,240,P_NIGHT);pspan(228,240,0,222,240,240,P_NIGHT);
        pbox(0,0,240,6,P_NIGHT);
    }
}
/* One continuous waterline shot. The train leaves before the launch
 * on the outward crossing. Reverse the order on the return journey. */
static void pcross(int out)
{
    int t=lens.t,p=lens.beat,pan=27*lens.slide/256,v=152+(out?-1:1)*(lens.slide-128)*38/256,h=v-57;
    psky(v,1);
    for(int i=0;i<3;i++)pcrane(24+101*i-pan*3/4,v,52,1);
    pmist(v);
    for(int x=27-pan;x<220;x+=190){
        pbox(x-6,h,14,77,P_IRON);pbox(x-5,h+8,2,66,P_PLUM);
        pbox(x-10,v+11,22,7,P_IRON);pbox(x-3,h-53,7,53,P_IRON);
        pbox(x-6,h-52,13,5,P_IRON);pglow(x,h-55,8,P_GOLD);
        for(int j=-4;j<=4;j++)pline(x,h-49,x+j*22,h-2,P_DECK);
        for(int j=0;j<17;j++)pbox(x-7+pwave(j*163+t,2),v+19+j,14,1,P_IRON);
    }
    int x=612*p/256-5-(out?0:220);
    for(int j=0;j<4;j++,x-=39){
        pbox(x,h-13,38,13,P_IRON);pbox(x,h-12,38,9,P_AMBER);
        pbox(x,h-10,38,6,P_NIGHT);
        for(int l=0;l<7;l++)pbox(x+2+l*5,h-9,4,4,prand(l,j)<46?P_GLASS:P_CREAM);
        if(!j)pglow(x+38,h-5,7+lens.kick/9,P_GOLD);
    }
    pbox(0,h-1,240,8,P_IRON);pbox(0,h,240,1,P_EDGE);
    for(int j=-pan;j<240;j+=16){
        pline(j,h+6,j+8,h+1,P_EDGE);pline(j+8,h+1,j+16,h+6,P_EDGE);
    }
    x=p*434/256-40-(out?156:0);
    int y=v+35+pwave(t*4,2);
    for(int j=0;j<90;j++){
        int u=(prand(j,7)+t*8/5)&255;
        pbox(x-8-u*72/256,y+u*(prand(j,8)/16-6)/256,2+prand(j,27)/37,1,u>130?P_SURF:P_WAKE);
    }
    pspan(x-23,x+27,y-10,x-18,x+17,y,P_NIGHT);
    pbox(x-20,y-9,43,3,P_HULL);pbox(x-12,y-19,24,9,P_TAN);pbox(x-14,y-21,28,3,P_IRON);
    for(int i=0;i<4;i++)pbox(x-11+6*i,y-17,4,5,i==3?P_CREAM:P_DARK);
    pbox(x-3,y-32,2,13,P_IRON);pbox(x-8,y-28,12,1,P_IRON);
    pglow(x-2,y-32,7+lens.kick/7,P_GOLD);pglow(x+17,y-10,6+lens.chord/8,P_AQUA);
    for(int j=0;j<11;j++)pbox(x-18+pwave(t+j*154,5),y+2+j,34,1,j<4?P_RUST:P_IRON);
}
/* The same commuter in long coat and high collar, sometimes with a
 * companion. Feet stay at the platform edge while the scarf lifts. */
static void pwait(int x,int floor,int u,int scarf)
{
    static const uint8_t coat[]={
        0x68,0x59,0x4a,0x4b,0x49,0x59,0x68,0x48,0x39,0x2a,
        0x2a,0x2a,0x2a,0x2a,0x2a,0x29,0x29,0x29,0x19,0x19,0x1a,0x1a
    };
    int top=floor-u*30;
    for(int i=0;i<22;i++){
        int a=coat[i]>>4,b=coat[i]&15;
        pbox(x+(a-6)*u,top+i*u,(b-a+1)*u,u,P_NIGHT);
        if(i<14)pbox(x+(b-5)*u,top+i*u,u,u,i==4 || i==5?P_COPPER:P_STEEL);
    }
    /* The camera and footsteps decelerate together. The walking
     * distance, rather than the beat, sets the angle of the legs. */
    int walk=scarf==P_STEEL || scarf==P_WALL;
    int step=walk?pwave(lens.slide*15+u*120,u*3):0;
    for(int i=-1;i<=1;i+=2){
        int a=x+2*u*i;
        if(walk){
            pspan(a,a+2*u,floor-8*u,a+step*i,a+2*u+step*i,floor,P_NIGHT);
            a+=step*i;
        }else pbox(a,floor-8*u,2*u,8*u,P_NIGHT);
        pbox(a,floor-u,4*u,u,P_NIGHT);
    }
    pbox(x-2*u,top+6*u,6*u,2*u,scarf);
    if(walk){
        if(scarf==P_STEEL){
            pbox(x-4*u,top-2*u,7*u,5*u,P_NIGHT);
            int bag=x-7*u-step/3;
            pbox(bag+2*u,floor-10*u,3*u,2*u,P_NIGHT);
            pbox(bag,floor-8*u,6*u,6*u,P_NIGHT);
            pbox(bag+u,floor-7*u,4*u,1,P_STEEL);
        }else{
            pbox(x-3*u,top+2*u,9*u,u,P_NIGHT);
            pbox(x-6*u,top+10*u,3*u,8*u,P_IRON);
            pbox(x-6*u,top+12*u,2*u,u,P_RUST);
            if(u==2 && (lens.weather==2 || (lens.seed&128))){
                /* Shelter the rear traveller. The pole ends in their hand. */
                int a=x+4,y=top-6+pwave(lens.slide*30,1);
                pbox(a,y,1,33,P_STEEL);
                for(int j=0;j<5;j++){
                    int w=5+7*j-j*j/2;
                    pbox(a-w,y-9+3*j,w*2,3,j?P_NIGHT:P_RUST);
                }
            }
        }
    }else if(scarf==P_TAN){
        pbox(x-3*u,top,7*u,3*u,P_RUST);
        pbox(x,top-2*u,2*u,2*u,P_TAN);
        pline(x+3*u,top+14*u,x+7*u,top+12*u,P_STEEL);
        pline(x+7*u,top+12*u,x+8*u,top+7*u+pwave(lens.t*7,2),P_TAN);
    }
    else for(int i=0;i<14;i++)
        pbox(x-(i+2)*u,top+7*u+i*u/4+pwave(38*i+2*lens.t,u)*i/12,u,2*u,scarf);
    pline(x-u,top+10*u,x-2*u,top+16*u,P_WALL);
    pline(x-2*u,top+16*u,x+u,top+17*u,P_WALL);
}
static void pplatform(void)
{
    int a=30-lens.slide/4;
    int y=204;
    /* Pools of light under a concrete canopy. */
    pbox(0,0,240,24,P_NIGHT);pbox(0,22,240,5,P_STEEL);
    pbox(0,170,240,70,P_DECK);
    for(int j=0;j<40;j++)pbox(prand(j,12),172+prand(j,2)/4,prand(j,7)/3,1,P_WALL);
    pbox(0,170,240,3,P_REFLECT);pbox(0,173,240,2,P_NIGHT);
    for(int x=a-34;x<270;x+=153){
        pbox(x,26,9,163,P_INK);pbox(x,26,2,163,P_EDGE);
        pline(x,58,x+29,26,P_INK);
        pbox(x+40,27,57,3,P_BULB);
        for(int i=0;i<16;i++)pbox(x+41+prand(i,x-a)/8,y+2*i-22,prand(i,89)/12,1,P_EDGE);
    }
    /* The cast belongs to the location, including on an audio recall.
     * Leave some empty platforms between crowds. */
    unsigned cast=lens.seed;
    if(cast&3){
        int man=116+a/2+lens.slide*3/8;
        if(cast&64)pwait(man+25,179,1,P_WALL);
        pwait(man,185,2,cast&8?P_WALL:P_STEEL);
    }
    int x=77+a;
    pbox(x-24,y,57,2,P_BRICK);
    pwait(x,y,3,P_AMBER);
    if(cast&16)pwait(x+28,y+3,2,P_TAN);
    pbox(0,227,240,13,P_INK);
}
static void pside(port_site_t site,int progress)
{
    int t=lens.t,d=lens.travel*43/340;
    if(site.kind==PORT_SEA || site.from==PORT_SEA){
        lens.beat=progress;pcross(site.kind==PORT_SEA);
        if(site.key&4){
            pbox(0,225,240,15,P_INK);
            pbox(0,199,240,3,P_NIGHT);
            for(int x=lens.slide/9;x<240;x+=41)pbox(x,201,2,25,P_INK);
            pwait(25+lens.slide/7,229,2,P_RED);
            if(site.key&8)pwait(57+lens.slide/7,229,1,P_TAN);
        }
        return;
    }
    if(site.kind==PORT_VAULT){
        int x=120+pwave(t/5,8),y=116+pwave(t/3+256,3);
        pbox(0,0,240,240,P_IRON);
        pspan(x-300,x+300,y+150,x,x,y,P_NIGHT);
        for(int s=-1;s<=1;s+=2){
            ptri((port_xy_t){x,y},(port_xy_t){x+s*200,y-200},(port_xy_t){x+s*200,y+100},P_LOCK);
            for(int i=1;i<5;i++)pline(x+s*i*45,0,x,y,i==1?P_BEAM:P_INK);
            for(int i=-2;i<=1;i++)pline(x+s*180,y+i*53,x,y,P_INK);
        }
        for(int i=0;i<13;i++){
            int r=6400/(36+(i+1)*42-(lens.travel*42/680)%42);
            int c=r<30?P_BEAM:P_BULB;
            pbox(x-r,y-r,2*r,1,c);
            for(int s=-1;s<=1;s+=2){
                pbox(x+s*r,y-r,1,3*r/2,c);
                pbox(x+s*r*6/5,y-r/2,2,r/2,P_REFLECT);
            }
        }
        pglow(x,y,24+lens.energy[2]/28,P_AQUA);pbox(x-6,y-7,13,14,P_WHITE);
        for(int i=1;y+i<240;i++){
            int dx=pwave(t+i*431,3),w=i*16/10;
            for(int u=-w;u<w;u++){
                int a=x+u+dx;
                if((unsigned)a<240){
                    unsigned q=PORT_PIX[(y-i/2)*240+a];
                    PORT_PIX[(y+i)*240+a]=q==P_WHITE?P_WAKE:q>=P_AQUA?P_BEAM:q==P_IRON?P_NIGHT:q;
                }
            }
            pbox(x-w,y+i,2,1,P_HULL);pbox(x+w,y+i,2,1,P_HULL);
        }
        return;
    }
    if(site.kind==PORT_BRIDGE){
        psky(147,1);
        /* The crane travelling across the seam keeps its identity. */
        int yard=d/4;
        for(int i=-1;i<=4;i++)pcrane(i*85-yard%85,146,75+((yard/85+i)&3)*13,1);
        pmist(147);
        for(int x=-d%177-177;x<240;x+=177){
            for(int s=-1;s<=1;s+=2)pspan(x+88+s*88-4,x+88+s*88+4,217,x+85,x+91,27,P_NIGHT);
            pbox(x+87,26,2,192,P_INK);pglow(x+86,153,8+lens.kick/5,P_GOLD);
        }
        pbox(0,19,240,7,P_NIGHT);pbox(0,211,240,29,P_INK);return;
    }
    psky(126,1);
    if(site.key&8){
        /* Slab estates. Scattered warm rooms behind the passing train. */
        for(int i=0;i<6;i++){
            int x=i*58-38-lens.slide/7,y=48+prand(i,7)/6;
            pbox(x,y,55,127-y,P_STEEL);
            pbox(x,y,6,127-y,P_IRON);
            pbox(x+15,y-5,12,5,P_WALL);
            pbox(x+31,y-14,1,14,P_IRON);
            pbox(x+27,y-11,9,1,P_IRON);
            for(int j=0;j<6;j++)for(int r=0;r<9;r++){
                int v=prand(i*39+r,j);
                pbox(x+9+7*j,y+5+r*9,5,5,v>223?P_TAN:v>178?P_VENT:P_WALL);
            }
        }
    }
    pmist(126);
    pbox(0,126,240,114,P_SHADOW);
    for(int j=0;j<4;j++){
        int x=(t*72/100+58)%1540-465+j*111;
        pbox(x,127,110,31,P_HULL);pbox(x,130,110,21,P_STEEL);pbox(x,150,110,3,P_AMBER);
        for(int k=0;k<9;k++){
            int a=x+4+k*117/10;
            if(k==2 || k==6)pbox(a-1,129,12,28,P_HULL);
            pbox(a,132,9,10,P_INK);pbox(a+1,133,7,8,prand(k,j)<41?P_VENT:P_SMOKE);
            pbox(a+1,133,7,1,P_WINDOW);
            if(prand(k,j+4)<112){
                pbox(a+4,136,2,2,P_DARK);
                pbox(a+3,138,4,3,P_DARK);
            }
        }
    }
    for(int y=161;y<240;y++){
        if(y%15==0)pbox(0,y,240,2,P_EDGE);
        else for(int j=0;j<6;j++)pbox((j*43+prand(y,j)+2048-d*y/160)%256-12,y,13,1,P_DECK);
    }
    for(int x=84-(d*68/100)%202-202;x<240;x+=202){
        pbox(x,29,6,141,P_INK);pbox(x-12,37,27,2,P_INK);pbox(x-8,70,34,2,P_INK);
        for(int y=37;y<78;y+=34)for(int j=0;j<202;j+=10){
            int u=14-j*(202-j)/740,v=14-(j+10)*(192-j)/740;
            for(int l=0;l<=4;l+=4)pline(x+j,y+l-u+14,x+j+10,y+l-v+14,P_INK);
        }
        pline(x,90,x+22,71,P_INK);pglow(x+13,104,6,P_GOLD);
        pbox(x-54,83,2,78,P_INK);pglow(x-53,83,10+lens.kick/6,P_GOLD);
    }
    if(!(site.key&32)){pplatform();return;}
    for(int x=-d*17/10%43;x<240;x+=43)pbox(x,193,3,47,P_INK);
    pbox(0,196,240,4,P_INK);pbox(0,209,240,2,P_INK);
}

static void port_frame(port_site_t site,int cam,int t,int beat,int slide)
{
    /* Replay the exposure of the opening attack. Dissolve to the live
     * post-master bands within the first eighth of a beat. */
    for(int i=0;i<4;i++){
        int w=clamp((t*amb.global[G_BPM])/3,0,256);
        int light=64+(site.key&127);
        lens.energy[i]=light+((lens.energy[i]-light)*w>>8);
    }
    lens.seed=site.key;lens.kind=site.kind;lens.cam=cam;lens.t=t;lens.beat=beat&65535;
    lens.slide=slide;lens.phase=prand(7,5)*4;lens.flip=site.key&1?-1:1;
    /* Hold weather across reverse angles. A remembered view carries
     * its light even when a different beat is playing underneath. */
    int sky=prand(81,43);
    lens.weather=sky&3;
    if(sky&4){
        if(site.mood==1)lens.weather=1+((sky>>3)&1);
        if(site.mood==2)lens.weather=(sky&8)?3:0;
    }
    lens.kick=clamp((lens.energy[0]-65)*2/3,0,100);
    lens.chord=clamp((lens.energy[2]-65)*2/3,0,100);
    lens.rim=clamp((lens.energy[3]-40)*2/3,0,100);
    port_lamps();
    if(cam==3 && site.kind==PORT_VAULT && site.from!=PORT_SEA)psky(240,1);
    if(cam==3)pside(site,(beat>>10)&255);else pscene();
    if(lens.weather==2 && site.kind!=PORT_VAULT){
        for(int i=0;i<134;i++){
            unsigned r=grid_hash(i,lens.seed);
            int a=i%3+1;
            int u=(r+t*a/13+pwave(t+i*18,4))&255;
            int v=((r>>8)+t*a/6)&255;
            if(!site.kind && cam==3 && v<31)continue;
            pbox(u,v,1,1+(a==3),a==3?P_LAMP:P_COLD);
        }
    }
}
static void port_draw(void)
{
    cv_begin(240,PORT_ROWS,0);
    unsigned pos=bono_bar_fraction(bono_time.phase);
    unsigned tick=(port_run.bar<<16)+pos;
    int t=(tick*375u/(unsigned)amb.global[G_BPM])>>10;
    lens.travel=(int)(tick*340u>>14);
    unsigned shot=tick;
    /* A two-bar insert has its own full camera move. */
    if(port_run.site.fast)shot=tick*2;
    int slide=(shot>>10)&255;
    for(int j=0;j<4;j++)lens.energy[j]=port_light[j];
    port_frame(port_run.site,port_run.cam,t,port_run.cam==3?shot:tick,slide*slide*(768-2*slide)>>16);
    for(unsigned y=0;y<240;y+=PORT_ROWS){
        lcd_sync();
        for(unsigned i=0;i<240*PORT_ROWS;i++){
            unsigned q=i+y*240;
            cv_px[i]=PORT_PAL[4*PORT_PIX[q]+((q*q*2654435761u)>>30)];
        }
        _Static_assert(PORT_ROWS>=18 && 2*ZEN_MARK_PIX<=240*PORT_ROWS,"mark fits developed strip");
        if(!y)zen_wordmark(cv_px+240*PORT_ROWS);
        cv_blit(0,y);
    }
}
#undef PC
#undef PORT_PIX
#undef PORT_PAL
