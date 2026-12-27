/* SPDX-License-Identifier: GPL-3.0-only */
static int zen_sin(unsigned phase){return SINE[phase&1023u]>>8;}
static int zen_abs(int x){return x<0?-x:x;}
typedef struct {uint16_t sky,ink,far,near,accent,light;} zen_colour_t;
enum { Z_DUNES,Z_ALPS,Z_TOWN,Z_QUAY,Z_SEA,Z_WOODS,Z_BRIDGE,Z_BIOMES };
/* Keep the four adjacent route samples used by the parallax planes on the
 * stack. Scenery depends on world position, so revisiting a tile is stable. */
typedef struct {uint8_t biome,lift;} zen_stop_t;
typedef struct {uint8_t weight[Z_BIOMES];int8_t lift;} zen_region_t;
static void zen_stops(zen_stop_t stops[4],unsigned distance,unsigned seed)
{
    unsigned origin=(distance>>9)-1u;
    for(unsigned i=0;i<4;i++){
        unsigned cell=origin+i,h=amb_hash(seed+cell);
        stops[cell&3]=(zen_stop_t){h%Z_BIOMES,(h>>8)&63};
    }
}
static zen_region_t zen_region(const zen_stop_t stops[4],unsigned route)
{
    unsigned cell=route>>9,phase=route&511;
    zen_stop_t a=stops[cell&3],b=stops[(cell+1)&3];
    zen_region_t r={{0},0};
    int into=clamp((int)phase-128,0,255);
    r.weight[a.biome]=255-into;
    r.weight[b.biome]+=into;
    r.lift=(int)a.lift-32+(((int)b.lift-a.lift)*(int)phase>>9);
    return r;
}
static int zen_ridge(unsigned world,const zen_region_t *r,int depth,int open)
{
    int wave=zen_sin(world*2)+zen_sin(world*5+83)/3;
    unsigned ridge=world+(depth*71u);
    int spine=(int)((ridge+zen_sin(ridge*3)/8)&127);
    int peak=zen_abs(spine-64)+zen_abs((int)((ridge*3+37)&63)-31)/2;
    peak+=zen_sin(ridge*5)/12;
    int height=135+depth*26+r->lift/2+wave*(14-open/3)/128;
    /* A long windward dune face meets a short steep slip face. */
    int slip=(int)((world+depth*53u)&127);
    height-=r->weight[Z_DUNES]*(slip<96?slip/5:(128-slip)*3/5)/256;
    height-=r->weight[Z_ALPS]*peak*(55-open/2)/(256*64);
    int coast=r->weight[Z_SEA];
    height=(height*(255-coast)+(139+depth*7)*coast+127)/255;
    return height;
}
/* A retaining wall climbs beside the track into the first covered bay.
 * All heights and colours at the inner jamb meet the tunnel cross-section. */
static const uint8_t zen_arch_curve[]={28,19,14,10,7,5,3,2,1,0};
static void zen_portal(int edge,int side,uint16_t wall,uint16_t rib,uint16_t sill)
{
    for(int col=0;col<32;col++){
        int x=edge+(side<0?-3*(col+1):3*col);
        if(x<=-3 || x>=240)continue;
        int foot=166+(col>19?(col-19)*6:0);
        cv_rect(x,foot,3,240-foot,wall);
        cv_rect(x,foot,3,4,rib);
        if(foot<180)cv_rect(x,180,3,2,rib);
        if(foot<212)cv_rect(x,212,3,28,sill);
        if(col>=24)continue;
        int roof=col<6?0:(col-5)*(col-5)/4;
        int underside=foot;
        if(col>=3 && col<23){
            int offset=col-3;
            underside=68+zen_arch_curve[offset<10?offset:19-offset];
        }
        cv_rect(x,roof,3,underside-roof,wall);
        cv_rect(x,roof,3,clamp(25-roof,2,25),sill);
        if(underside<166)cv_rect(x,underside-3,3,3,rib);
    }
}
/* A side window crosses one seeded tunnel per 16 bars. Both portals move
 * along the same foreground track, so entrance and daylight slide past. */
static void zen_tunnel(unsigned time,unsigned seed)
{
    unsigned h=amb_hash(seed+(time>>12));
    int start=512+(int)(h&2047),position=(int)(time&4095)-start;
    int length=440+(int)((h>>12)&255);
    int left=clamp(240-position,0,240),right=clamp(240-position+length,0,240);
    uint16_t wall=RGB(28,32,35),rib=RGB(39,43,46),sill=RGB(20,24,27);
    zen_portal(240-position,-1,wall,rib,sill);
    zen_portal(240-position+length,1,wall,rib,sill);
    if(left>=right)return;
    /* One seeded choice per route cell selects the architecture for its entire tunnel.
     * In a gallery only masonry is painted: the openings retain the live scene. */
    int gallery=((h>>24)&7)!=7; /* Seven open galleries per enclosed bore on average. */
    if(gallery){
        for(int x=left;x<right;){
            unsigned phase=(unsigned)(x+position-240)%96;
            int w=clamp(3-(int)(phase%3),1,right-x);
            unsigned column=phase/3;
            if(column>=3 && column<23){
                unsigned offset=column-3;
                int top=68+zen_arch_curve[offset<10?offset:19-offset];
                cv_rect(x,0,w,top-3,wall);
                cv_rect(x,top-3,w,3,rib);
            }else cv_rect(x,0,w,166,wall);
            x+=w;
        }
        cv_rect(left,166,right-left,74,wall);
        cv_rect(left,166,right-left,4,rib);
    }else cv_rect(left,0,right-left,240,wall);
    cv_rect(left,0,right-left,25,sill);
    cv_rect(left,180,right-left,2,rib);
    cv_rect(left,212,right-left,28,sill);
    for(int x=240-position;x<right;x+=96){
        if(x>=left)cv_rect(x,25,clamp(right-x,0,4),187,rib);
        for(int row=0;row<3;row++){
            int joint=x+12+((row&1)*39);
            if(joint>=left && joint+14<right){
                int yy=(gallery?182:119)+row*9;
                cv_rect(joint,yy,1,6,rib);
                cv_rect(joint,yy+6,14,1,rib);
            }
        }
        int lamp=x+(gallery?81:38);
        if(lamp>=left+8 && lamp+18<=right){
            /* A dim amber pool under a sconce reads as light on stone. */
            cv_rect(lamp-7,88,24,15,RGB(37,37,34));
            cv_rect(lamp-4,87,18,9,RGB(50,44,35));
            cv_rect(lamp-2,83,14,6,rib);
            cv_rect(lamp,86,10,2,RGB(246,200,125));
        }
    }
    if(left)cv_rect(left,0,3,240,rib);
    if(right<240)cv_rect(right-3,0,3,240,rib);
}
/* Distant stratocumulus seen broadside. Each seeded bank has a level base
 * and overlapping domes. Weather changes their contrast, never their height. */
static void zen_clouds(unsigned drift,unsigned seed,int cover,uint16_t sky,int altitude)
{
    for(int i=-1;i<3;i++){
        unsigned h=amb_hash(seed+(drift>>7)+(unsigned)i);
        int strength=clamp(cover-(int)(h&31),0,65);
        if(!strength)continue;
        int left=i*128-(int)(drift&127)+(int)((h>>5)&15);
        int base=27+(int)((h>>9)&31)-altitude;
        uint16_t body=ux_mix(sky,RGB(139,152,161),strength);
        uint16_t shade=ux_mix(sky,RGB(93,109,122),strength);
        int centre=43+(int)((h>>14)&31),height=11+(int)((h>>19)&15);
        int width=100+(int)((h>>24)&63);
        for(int x=0;x<width;x+=3){
            if(left+x<=-3 || left+x>=240)continue;
            int dx=x-centre;
            int crown=height-(dx*dx>>6);
            dx=x-width*2/3;
            int shoulder=height*2/3-(dx*dx>>7);
            int depth=crown>shoulder?crown:shoulder;
            dx=x-width/2;
            int shelf=7-(dx*dx>>9);
            if(depth<shelf)depth=shelf;
            if(depth<=0)continue;
            int foot=base+(depth>>4);
            cv_rect(left+x,foot-depth,3,depth,body);
            cv_rect(left+x,foot-1-depth/5,3,1+depth/5,shade);
        }
    }
}
/* A continuous stratus ceiling. Each band carries its own wind and a
 * scalloped underside; distant cloud is lighter toward the horizon. */
static void zen_stratus(unsigned distance,unsigned seed,int weather16,uint16_t sky)
{
    int cover=weather16/16;
    int amount=clamp((cover-24)*3,0,100);
    if(!amount)return;
    /* Sheets overlap from the horizon towards the viewer. Each arrives at
     * a different point along the route, with a long, shallow leading lip. */
    for(int band=0;band<9;band++){
        unsigned key=amb_hash(seed+239u*band);
        unsigned wind=distance/(14-band);
        int level=144-18*band+(int)((key>>9)&7);
        int lead=(int)(key%131)-65;
        uint16_t body=ux_mix(sky,RGB(145-6*band,156-6*band,164-5*band),amount);
        uint16_t lip=ux_mix(body,RGB(213,204,180),clamp(83-cover,2,29));
        for(int x=0;x<240;x+=3){
            unsigned pos=x+wind;
            int broad=zen_sin(pos*2+key)/21;
            int fine=zen_sin(pos*6+(key>>9))/46;
            int reach=x+(weather16-320)*7/16-318+lead;
            if(reach<=0)continue;
            int length=54+(int)((key>>16)&63);
            int taper=clamp(reach*128/length,0,128);
            taper=taper*taper*(384-2*taper)>>14;
            int base=level+broad+fine-(128-taper)/12;
            int depth=(37+(int)(key&7)+broad+fine)*taper/128;
            if(depth<1)continue;
            int top=base-depth;
            cv_rect(x,top,3,depth,body);
            cv_rect(x,top,3,1+depth/10,lip);
        }
    }
}
/* Latch one lunar phase per night as the sun crosses below the ridge. */
static void zen_update_moon(int colour,unsigned seed)
{
    if(colour>=0)ambr.train_moon_up=0;
    if(colour>=-24 || ambr.train_moon_up)return;
    ambr.train_moon_phase=amb_hash(seed+0xa35bu+ambr.train_nights++)&7;
    ambr.train_moon_up=1;
}
static void zen_moon(int x,int y,unsigned phase,uint16_t ink)
{
    if(!phase)return;
    int lit=phase<=4?(int)phase:8-(int)phase;
    int side=phase<=4?1:-1;
    /* A narrow crescent scatters less light, centred toward the bright limb.
     * Blend into each sky pixel to preserve its gradient and the stars. */
    int radius=9+2*lit,centre=x+side*(4-lit);
    for(int dy=-radius;dy<=radius;dy++){
        int row=y+dy+cv_oy;
        if(row<0 || row>=(int)cv_h)continue;
        for(int dx=-radius;dx<=radius;dx++){
            int col=centre+dx,fall=radius*radius-dx*dx-dy*dy;
            if(fall<=0 || col<0 || col>=(int)cv_w)continue;
            int alpha=(fall*(8+3*lit))/(radius*radius);
            uint16_t *pixel=cv_px+row*cv_w+col;
            *pixel=swap16(ux_mix(swap16(*pixel),ink,alpha));
        }
    }
    /* The terminator follows an ellipse, mirrored for waning phases. */
    for(int dy=-7;dy<=7;dy++){
        int span=7;
        while(span*span+dy*dy>49)span--;
        int edge=(2-lit)*span/2;
        cv_rect(x+(side>0?edge:-span),y+dy,span-edge+1,1,ink);
    }
}
/* Decide once per mountain stop; blend its influence across the same
 * approach and departure as the terrain. */
static int zen_snow_weight(const zen_stop_t stops[4],unsigned distance,unsigned seed)
{
    unsigned cell=distance>>9;
    int cross=clamp((int)(distance&511)-128,0,255),weight=0;
    for(unsigned k=0;k<2;k++)
        if(stops[(cell+k)&3].biome==Z_ALPS && amb_hash(seed+cell+k+0x4d39u)%3==0)
            weight+=k?cross:255-cross;
    return weight;
}
static void zen_precipitation(unsigned time,unsigned seed,int count,int snow,uint16_t sky,uint16_t light)
{
    if(!count)return;
    uint16_t ink[3];
    for(int z=0;z<3;z++)
        ink[z]=ux_mix(sky,light,(snow?38:19)+z*(snow?22:16));
    for(int i=0;i<count;i++){
        unsigned id=amb_hash(seed+37u*i+(snow?973u:105u));
        int z=id%3;
        unsigned fall=(snow?time*(unsigned)(2+z)/8:time*(unsigned)(7+4*z)/4)+(id&255);
        unsigned pass=amb_hash(id+(fall>>8));
        int y=(int)(fall&255)-8;
        int x=(int)(pass&255)-(snow?y/5:y/3);
        if(snow)x+=zen_sin(time*(1+z)+(id>>8))/(13-2*z);
        x=(int)((unsigned)(x+8)&255)-8;
        if(snow){
            cv_rect(x,y,1+(z==2),1+(z==2),ink[z]);
        }else{
            int len=2+2*z+(int)((pass>>9)&1);
            cv_line(x,y,x-len/3,y+len,ink[z]);
        }
    }
}
/* One storm opportunity per two bars. Its timing, position and jagged
 * path stay fixed across both LCD strips and repeated draws of a frame. */
static int zen_lightning(unsigned time,unsigned seed,int drops,int snow)
{
    if(drops<12 || snow>32)return 0;
    unsigned h=amb_hash((time>>9)+seed+0x93d7);
    if((h&3)!=0)return 0;
    int age=(int)(time&511)-(int)((h>>4)&447);
    return age>=0 && age<18?18-age:0;
}
static void zen_strike(unsigned time,unsigned seed,int strength,uint16_t sky)
{
    unsigned path=amb_hash(seed+(time>>9)+0xb125);
    int x=30+(int)(path%175),y=50+(int)((path>>12)&31);
    uint16_t ink=ux_mix(sky,RGB(221,223,227),strength*4);
    for(int i=0;i<7;i++){
        int next=x+((int)(path&15)-7);
        cv_line(x,y,next,y+8,ink);
        if(i==3)cv_line(x,y,x-8,y+10,ux_mix(ink,sky,46));
        x=next;y+=8;path>>=4;
    }
}
/* Landmarks in side elevation. Each band describes its top and bottom
 * scanlines relative to a single ground point; 0/1/2 are shade, face, light. */
typedef struct {int8_t y,rows,left,right,end_left,end_right,tone;} zen_band_t;
static const zen_band_t zen_fir[]={
    {-3,4,-1,0,-1,0,0},{-22,10,0,0,-5,4,0},{-17,10,-1,1,-7,6,0},
    {-12,10,-2,1,-9,7,0},{-20,5,0,0,-3,0,1},{-11,6,-2,-1,-6,-2,1}
};
static const zen_band_t zen_cottage[]={
    {-10,14,-9,8,-9,8,1},{-17,8,-4,4,-11,10,0},{-17,4,4,5,4,5,0},
    {-7,3,-6,-4,-6,-4,2},{-7,3,3,5,3,5,2},{-5,6,-1,1,-1,1,0}
};
static const zen_band_t zen_flats[]={
    {-18,18,-6,6,-6,6,0},{-20,3,-4,-2,-4,-2,0},
    {-15,3,-4,-2,-4,-2,2},{-15,3,2,4,2,4,2},
    {-9,3,-4,-2,-4,-2,2},{-9,3,2,4,2,4,2}
};
static const zen_band_t zen_scrub[]={
    {-3,4,-3,-1,-6,2,0},{-5,5,1,2,-2,5,1}
};
/* A columnar cactus with two elbows at different heights. */
static const zen_band_t zen_cactus[]={
    {-19,20,-1,0,-1,1,0},{-13,6,-5,-4,-5,-4,0},
    {-8,2,-5,0,-4,0,0},{-16,7,4,5,4,5,0},{-10,2,0,5,0,4,0}
};
static const zen_band_t zen_boat[]={
    {-3,4,-11,11,-7,7,0},{-19,16,0,0,0,0,0},{-18,13,-1,-1,-8,-1,2},
    {-14,10,1,1,1,7,1}
};
static void zen_landmark(int x,int y,const zen_band_t *band,int count,const uint16_t inks[3],int scale)
{
    for(int i=0;i<count;i++,band++){
        int top=y+(band->y*scale>>4);
        int rows=((band->y+band->rows)*scale>>4)-(top-y);
        if(top+rows+cv_oy<=0 || top+cv_oy>=120)continue;
        for(int row=0;row<rows;row++){
            int left=band->left+(band->end_left-band->left)*row/(rows>1?rows-1:1);
            int right=band->right+(band->end_right-band->right)*row/(rows>1?rows-1:1);
            cv_rect(x+(left*scale>>4),top+row,((right-left)*scale>>4)+1,1,inks[band->tone]);
        }
    }
}
static int zen_weather16(const zen_stop_t stops[4],unsigned distance,unsigned time,int open)
{
    unsigned cell=distance>>9;
    int lift=stops[cell&3].lift,next=stops[(cell+1)&3].lift;
    int pressure=clamp((50+2*(lift-32-open))*16+
        (next-lift)*(int)(distance&511)/16+zen_sin(time/32)*2,0,140*16);
    /* Fair stretches last until the wetter side of the route distribution.
     * Keep the approach continuous, including sub-pixel cloud-front travel. */
    return clamp((pressure-54*16)*11/4,0,140*16);
}
static unsigned zen_orbit(unsigned time){return time/16+16;}
/* Project a twisting sheet of distant starlings. Each bird keeps its place
 * in the sheet. A travelling turn folds the centreline and banks the sheet
 * almost edge-on, forming dark knots that open out again. */
static void zen_murmuration(int age,unsigned seed,uint16_t ink)
{
    int members=14+((seed>>17)&7),head=275-age+age/8;
    int height=55+((seed>>21)&7);
    unsigned pulse=seed+age*(4u+((seed>>26)&1u)),curl=6u+((seed>>28)&3u);
    int tilt=zen_sin(pulse+256);
    /* Neighbours share local curvature. Evaluate the three sine lookups
     * once per cross-section regardless of how many birds it contains. */
    for(unsigned along=0;along<128;along+=2){
        unsigned turn=pulse+along*curl;
        int bend=zen_sin(turn),bank=zen_sin(turn+256);
        int column=head+(int)along+bank/4;
        if(column < -12 || column>251)continue;
        int centre=height+bend/7+zen_sin(seed-age+along*4u)/12+
                   ((tilt*((int)along-64))>>9);
        int taper=150-zen_abs(2*(int)along-127);
        unsigned bird=amb_hash(seed+along);
        for(int i=0;i<members;i++){
            bird=1664525u*bird+1013904223u;
            int depth=(int)((bird>>8)&31)+(int)((bird>>13)&31)-31;
            depth=depth*taper/160;
            int x=column+(depth*bend>>9)+(int)((bird>>20)&3)-1;
            if(seed&128u)x=239-x;
            int y=centre+(depth*bank>>7)+(int)((bird>>24)&7)-3;
            cv_pset(x,y,ink);
        }
    }
}
/* Choose once per four-bar stretch, using its starting biome and weather.
 * The group enters and leaves the window before the next choice. */
static void zen_birds(unsigned time,unsigned seed,zen_stop_t stop,uint16_t ink)
{
    unsigned cell=time>>10,h=amb_hash((seed^0xb17du)+cell);
    if(cv_oy || (h&3)!=0)return; /* All wings fit in the upper LCD strip. */
    if(zen_sin(zen_orbit(time&~1023u)+256)<0 || stop.lift>51)return;
    int age=(int)(time&1023)-(int)((h>>8)&511);
    if(age<0 || age>=510)return;
    int coastal=stop.biome==Z_SEA || stop.biome==Z_QUAY;
    int soaring=stop.biome==Z_DUNES || stop.biome==Z_ALPS;
    int flock=!soaring && ((h>>2)&7)==0;
    if(flock && !coastal){zen_murmuration(age,h,ink);return;}
    int count=flock?17+(int)((h>>17)&7):1;
    int head=253-age+(flock?age/8:0);
    int height=flock?54+(int)((h>>21)&15):31+(int)((h>>21)&31);
    for(int i=0;i<count;i++){
        int x=head,y=height;
        unsigned phase=(unsigned)age*(coastal?4:soaring?2:10)+i*127u+h;
        if(flock){
            /* Gulls turn in sequence along the two arms of the V. */
            int rank=(i+1)/2;
            unsigned turn=age*4u-rank*37u+h;
            int spread=7+zen_sin(turn)/40;
            x+=rank*11+(i&1)*2;
            y+=((i&1)?1:-1)*rank*spread/4;
            y+=zen_sin(turn)/10;
        }
        if(h&128)x=239-x;
        if(x < -8 || x>247)continue;
        y+=zen_sin(phase/8)/32;
        int wing=soaring?1:zen_sin(phase)/46;
        int width=soaring?7:coastal?(flock?4:6):3;
        for(int side=-1;side<=1;side+=2){
            int elbow=x+side*(width/2),shoulder=y-(coastal?2:0);
            cv_line(x,y+1,elbow,shoulder,ink);
            cv_line(elbow,shoulder,x+side*width,y-wing,ink);
        }
    }
}
static void zen_train(unsigned time,int open,zen_colour_t p)
{
    unsigned distance=time/2,seed=amb.policy.seed^ambr.train_session_seed;
    zen_stop_t stops[4];zen_stops(stops,distance,seed);
    /* Keep fractional route elevation for the front: integer weather steps
     * otherwise move every leading edge a dozen pixels in a single frame. */
    int weather16=zen_weather16(stops,distance,time,open);
    int weather=weather16/16;
    int cover=clamp(weather,0,100),rain=clamp(weather-104,0,30);
    int dark=clamp(42-open*2,0,90);
    uint16_t sky=ux_mix(p.sky,RGB(19,28,39),dark),land=ux_mix(p.near,RGB(38,47,53),dark/2);
    sky=ux_mix(sky,RGB(69,84,96),clamp(cover-45,0,55));
    int veil=clamp((cover-48)*2,0,94);
    sky=ux_mix(sky,RGB(154,168,178),veil);
    /* A 64-bar orbit, beginning just after high noon. Both LCD strips
     * sample the same transport clock, including while playback is paused. */
    unsigned orbit=zen_orbit(time);
    int altitude=zen_sin(orbit+256);
    int night=clamp(14-altitude,0,94);
    /* Stable material colours: weather moves through the sky, while terrain
     * follows only the longer daylight transition. */
    p.far=ux_mix(ux_mix(p.far,RGB(113,134,132),72),RGB(38,56,73),night);
    land=ux_mix(land,RGB(24,38,48),night);
    uint16_t haze=ux_mix(p.far,ux_mix(RGB(153,165,174),RGB(51,61,82),night),48),silhouette=ux_mix(TONO_INK,land,22);
    /* Daylight scattered near the horizon warms the clear gap below a front. */
    uint16_t daylight=ux_mix(RGB(92,147,164),RGB(37,54,72),dark);
    sky=ux_mix(daylight,sky,clamp(dark/2+veil,0,100));
    sky=ux_mix(sky,RGB(17,29,51),night);
    uint16_t horizon=ux_mix(sky,ux_mix(RGB(232,185,139),RGB(69,76,99),night),
        clamp(65-dark/2-veil/2,0,65));
    for(int y=0;y<240;y+=6)
        cv_rect(0,y,240,6,ux_mix(sky,horizon,clamp(y*100/142,0,100)));
    for(unsigned i=0;cover<65 && i<32;i++){
        unsigned h=amb_hash(seed+i);
        if(night>(int)(h&127))cv_pset((h>>8)&255,5+((h>>18)&127),ux_mix(sky,p.light,night));
    }
    zen_update_moon(altitude,seed);
    int moon=altitude<0;
    int east=zen_sin(orbit);
    int sx=120+(moon?-east:east)*3/4;
    int sy=183-zen_abs(altitude)*9/8;
    if(cover<98){
        if(moon){
            zen_moon(sx,sy,ambr.train_moon_phase,ux_mix(RGB(211,226,240),sky,cover/2));
        }else{
            uint16_t glow=ux_mix(sky,horizon,clamp(sy*100/142,0,100));
            uint16_t sunlight=ux_mix(RGB(247,156,102),RGB(255,224,163),altitude*100/128);
            sunlight=ux_mix(sunlight,horizon,clamp(cover-18,0,78));
            for(int ring=3;ring>0;ring--)
                tono_disc(sx,sy,10+ring*3,ux_mix(glow,sunlight,23-ring*6));
            tono_disc(sx,sy,10,sunlight);
        }
    }
    zen_clouds(distance/14,seed^0x63c5u,cover-44,ux_mix(sky,horizon,18),17);
    zen_clouds(distance/8,seed,cover,ux_mix(sky,horizon,30),0);
    zen_stratus(distance,seed,clamp(weather16,0,1600),sky);
    int cold=weather>87?zen_snow_weight(stops,distance,seed):0;
    int flash=zen_lightning(time,seed,rain,cold);
    if(flash)zen_strike(time,seed,flash,sky);
    zen_birds(time,seed,stops[(time>>10)&3],silhouette);
    uint16_t surf=ux_mix(RGB(107,147,153),RGB(42,59,72),night);
    uint16_t glint=ux_mix(surf,haze,48);
    uint16_t sand=ux_mix(RGB(210,170,110),land,22+night/2);
    uint16_t bench=ux_mix(p.far,land,45);
    uint16_t inks[3]={silhouette,ux_mix(land,haze,42),ux_mix(haze,p.light,38)};
    for(int j=0;j<3;j++){
        unsigned scroll=distance*2/(4-j);
        uint16_t dune=ux_mix(sand,j==0?haze:land,j==0?48:j==1?36:5);
        uint16_t colour=j==0?haze:j==1?bench:land;
        for(int x=0;x<240;x+=2){
            unsigned world=scroll+x,route=world*(4-j)/2;
            zen_region_t r=zen_region(stops,route);
            int y=zen_ridge(world,&r,j,open);
            /* Keep one atmospheric colour per ridge. Region weights describe
             * the shape and extent of features in world space. */
            cv_rect(x,y,2,240-y,colour);
            int dunes=r.weight[Z_DUNES];
            if(dunes){
                int crest=(int)((world+j*53u)&127);
                int face=4+(crest<96?crest/4:(128-crest)*3/4);
                /* A sand body reaches the foot of its ridge inland and
                 * pinches out to a shallow lens at the desert edge. */
                int thickness=(240-y)*dunes*dunes/(255*255);
                cv_rect(x,y,2,thickness,dune);
                cv_rect(x,y,2,face*dunes/256,sand);
            }
            if(!j && y<117){
                int tongue=(117-y)*(10+zen_sin(world*11)/16)/32;
                cv_rect(x,y,2,(1+tongue)*r.weight[Z_ALPS]/255,p.light);
            }
            if(j==2){
                int sea=r.weight[Z_SEA],bay=r.weight[Z_QUAY]/2+sea;
                int shore=y+(255-bay)/6;
                int depth=bay*(27+sea/3)/255;
                if(depth){
                    cv_rect(x,shore,2,depth,surf);
                    for(int row=1;row<=3;row++){
                        unsigned crest=world+time/(12-row*2)+row*37u;
                        if((crest&31)<(unsigned)(2+row*2))
                            cv_rect(x,shore+row*depth/5,2,1,glint);
                    }
                }
                int road=r.weight[Z_TOWN]-r.weight[Z_ALPS];
                if(road>=32){
                    int level=y+clamp((255-bay)/6-4,0,17);
                    cv_rect(x,level,2,road/32,silhouette);
                    if((world&31)<14 && road>170)cv_rect(x,level+road/64,2,1,p.light);}
                int bridge=r.weight[Z_BRIDGE];
                if(bridge>8){
                    int deck=235-bridge/8;
                    int pier=zen_abs((int)(world&63)-32);
                    int vault=3+(pier*pier>>5);
                    cv_rect(x,deck,2,pier>28?240-deck:vault,silhouette);
                    cv_rect(x,deck,2,1,haze);
                }
            }
        }
        if(!j)continue;
        for(int i=-1;i<9;i++){
            unsigned tile=i+scroll/32,world=tile*32,h=amb_hash(seed+tile+311u*j);
            unsigned offset=(h>>19)&15;
            world+=offset;
            zen_region_t r=zen_region(stops,world*(4-j)/2);
            int x=i*32-(int)(scroll%32)+(int)offset,y=zen_ridge(world,&r,j,open);
            int woods=r.weight[Z_WOODS];
            int scale=9+(int)((h>>24)&7)+6*(j-1);
            int town=r.weight[Z_TOWN],quay=r.weight[Z_QUAY],sea=r.weight[Z_SEA];
            /* Put wide masonry on the lower of its two footings. On
             * steeper banks leave the slope to trees and scrub. */
            int right=zen_ridge(world+8,&r,j,open);
            int footing=y>right?y:right;
            int buildable=sea<80 && zen_abs(y-right)<=3;
            int trees=woods+(j==2?r.weight[Z_ALPS]/4:0);
            if(sea<48 && trees>(int)(h%291)){
                zen_landmark(x,y,zen_fir,NELEM(zen_fir),inks,scale*(160+woods*3/8)/256);
                if(j==1 && (h&4) && woods>120){
                    zen_landmark(x+8,right,zen_fir,NELEM(zen_fir),inks,scale-4);
                }
            }
            if(j==1 && buildable && town+quay/2>60+(int)(h%170)){
                /* A ledge extends under the full facade into the slope. */
                int width=scale+2;
                cv_rect(x-width/2,footing-1,width,3,land);
                if(h&2)zen_landmark(x,footing-2,zen_cottage,NELEM(zen_cottage),inks,scale);
                else zen_landmark(x,footing-2,zen_flats,NELEM(zen_flats),inks,scale+town/40);
            }
            if(j!=2)continue;
            if(woods && woods<220 && (h&255)<(unsigned)(woods+48))
                zen_landmark(x,y,zen_scrub,NELEM(zen_scrub),inks,scale);
            if(r.weight[Z_DUNES]>156 && (h&7)==0)
                zen_landmark(x,y,zen_cactus,NELEM(zen_cactus),inks,scale);
            else if(r.weight[Z_DUNES]>64 && (h&3)==1){
                cv_line(x-3,y-6,x,y,silhouette);
                cv_line(x-4,y-2,x,y,silhouette);
            }
            if(buildable && quay>110+(int)(h%150)){
                int py=footing+(255-(quay/2+sea))/6-4;
                cv_rect(x,py,21,3,silhouette);cv_rect(x+3,py,2,9,silhouette);
                cv_rect(x+16,py,2,8,silhouette);
                if((h&3)==1){
                    cv_line(x+4,py,x+8,py-24,silhouette);cv_line(x+12,py,x+8,py-24,silhouette);
                    cv_rect(x+5,py-20,8,4,silhouette);
                    cv_line(x+2,py-17,x+26,py-27,silhouette);
                    cv_line(x+8,py-24,x+26,py-27,silhouette);
                    cv_rect(x+25,py-27,1,13,silhouette);
                }
            }else if(sea>96+(int)(h%144) && (h&3)==0){
                int py=y+(255-sea-quay/2)/6+sea/7;
                zen_landmark(x,py,zen_boat,NELEM(zen_boat),inks,scale);
            }
        }
    }
    int pole=248-(int)(time&255);
    cv_rect(pole,85,3,151,silhouette);cv_rect(pole-4,89,12,3,silhouette);
    for(int x=pole-256;x<=pole;x+=256){
        cv_line(x,89,x+128,103,silhouette);cv_line(x+128,103,x+256,89,silhouette);
    }

    if(weather>87){
        int flakes=clamp(weather-87,0,34)*cold/255;
        zen_precipitation(time,seed,rain*(255-cold)/255,0,sky,p.light);
        zen_precipitation(time,seed,flakes,1,sky,p.light);
    }
    cv_rect(0,235,240,5,silhouette);
    zen_tunnel(time,seed);

}
#include "bono_grid_draw.h"
#include "bono_port.h"
/* Preserve the actual scenery through the counters. Use spare space beyond
 * this 120-row strip for a tiny copy, never a second framebuffer. */
static void zen_wordmark(void)
{
    enum {W=42,H=13,X=6,Y=5};
    _Static_assert(CV_MAX>=240*120+W*H,"wordmark scratch fits the canvas");
    uint16_t *under=cv_px+240*120;
    uint16_t ink=swap16(TE_DARK?0xffff:0);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        uint16_t *pixel=&cv_px[(Y+y)*240+X+x];
        under[y*W+x]=*pixel;*pixel=0;
    }
    tono_logo(X+1,Y+1,3,0,0xffff);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        uint16_t *pixel=&cv_px[(Y+y)*240+X+x];
        *pixel=*pixel?ink:under[y*W+x];
    }
}
static void amb_draw_zen(void)
{
    if(ambr.zen_train==2){port_draw();return;}
    const grid_frame_t frame=grid_snapshot();
    int open=clamp(travel.colour/4,-18,18);
    int darkness=clamp(35-3*open,0,96);
    zen_colour_t p={ux_mix(TE_DARK?RGB(64,86,88):ABG,RGB(20,26,32),darkness),
        TE_DARK?TONO_PAPER:TONO_INK,amb_theme()?amb_accent(1):ALINE,
        amb_theme()?ux_mix(amb_accent(1),TONO_INK,52):ADIM,
        amb_theme()?amb_accent(0):TONO_ORANGE,TONO_PAPER};
    unsigned clock=ambr.step?((ambr.step-1)*16+ambr.phase*16/(FS*60u/(unsigned)(amb.global[G_BPM]*4))):0;
    for(int top=0;top<240;top+=120){
        cv_begin(240,120,ambr.zen_train?p.sky:0);cv_oy=-top;
        if(ambr.zen_train)zen_train(clock,open,p);else grid_paint(&frame,top);
        cv_oy=0;
        if(!top && ambr.zen_train)zen_wordmark();
        cv_blit_cells(0,top);
    }
}
