/* SPDX-License-Identifier: GPL-3.0-only */
/* Four promises either side of the current pulse. The preview is read-only. */
static void flow_timing_draw(void)
{
    cv_text(12,57,&AF_M,timing_names[timing_tab],AINK);
    if(timing_tab){
        amb_text(12,81,amb_crossfade()?"Overlap old and new voices":"Let the old voice ring out",ADIM,32);
        amb_text(12,103,amb_controls.walk[5]&4?"Keep my grid":"Vary my grid",amb_accent_text(2),26);
        amb_text(12,124,amb_controls.walk[5]&8?"Fixed sends and filters":"Echo and filter follow energy",amb_accent_text(3),32);
    }else{
        amb_text(12,83,"Wait between moves",ADIM,25);
        unsigned lo=amb_walk_value(1),hi=amb_walk_value(2);

        for(int i=0;i<32;i++){
            int active=i==0 || i==31 || i==(int)(lo*31/hi);
            int h=active?14:4;
            cv_rect(12+7*i,117-h,4,h,active?amb_accent(0):ALINE);

        }

        amb_text(12,126,lo==hi?"Fixed interval":"Within the range below",AINK,28);
    }
}

/* Tono 1.1 compass geometry. Only the labels and inputs come from Bono. */
static int flow_abs(int n){return n<0?-n:n;}
static void compass_dot(int x,int y,int offset,int chosen)
{
    int dark=0x10c3;
    if(chosen){
        for(int i=-6;i<=6;i++){
            int w=6-(i<0?-i:i);
            cv_rect(x-w,y+i,2*w+1,1,0xfc8a);
        }
        tono_disc(x,y,3,dark);tono_disc(x,y,1,0xffff);
    }else{
        tono_disc(x,y,3,dark);tono_disc(x,y,2,offset>0?0xfef5:0xae7a);
        if(offset>0)tono_disc(x,y,1,dark);
    }
}
static void amb_elapsed_text(char *s,unsigned seconds)
{
    if(seconds>=3600u){
        fmt_int(s,seconds/3600u);s+=str_len(s);*s++=':';
    }
    unsigned minutes=seconds/60u%60u;
    s[0]='0'+minutes/10;s[1]='0'+minutes%10;s[2]=':';
    s[3]='0'+seconds/10%6;s[4]='0'+seconds%10;s[5]=0;
}
/* Animate only screen positions, after label and collision avoidance.
 * Re-target from the last displayed frame if the next chord changes early. */
static struct {
    uint32_t start;
    uint8_t from[18],target[18],shown[18],lo,valid,moving;
} compass_motion __attribute__((section(".pool")));
static void compass_smooth(uint8_t *xy,int lo,uint32_t now)
{
    if(!compass_motion.valid){
        memcpy(compass_motion.target,xy,18);memcpy(compass_motion.shown,xy,18);
        compass_motion.valid=1;compass_motion.moving=0;
    }else if(memcmp(compass_motion.target,xy,18)){
        memcpy(compass_motion.from,compass_motion.shown,18);
        for(int i=lo;i<compass_motion.lo;i++){
            compass_motion.from[i]=compass_motion.shown[compass_motion.lo];
            compass_motion.from[i+9]=compass_motion.shown[compass_motion.lo+9];
        }
        memcpy(compass_motion.target,xy,18);
        compass_motion.start=now;compass_motion.moving=1;
    }
    compass_motion.lo=lo;
    if(!compass_motion.moving)return;
    uint32_t dt=now-compass_motion.start;
    if(dt>=800)compass_motion.moving=0;
    else{
        int t=dt*256/800;
        int weight=(t*t*(768-2*t)+32768)>>16;
        for(int i=0;i<18;i++)
            xy[i]=(compass_motion.from[i]*(256-weight)+xy[i]*weight+128)>>8;
    }
    memcpy(compass_motion.shown,xy,18);
}
/* One coordinate system for the forecast, timeline and free cursor. */
static int compass_y(int value){return 89-value*18/100;}
#include "bono_explore_display.h"

static void compass_field(void)
{
    for(int i=0;i<56;i++){
        int c=i<27?ux_mix(0x11aa,0x41c8,i*100/27):ux_mix(0x41c8,0x9286,(i-27)*100/28);
        for(int j=0;j<76;j+=4){
            int shade=j<38?j*20/38:40+(j-38)*40/38;
            cv_rect(8+4*i,51+j,4,4,ux_mix(c,0x0883,shade));
        }
    }
    for(int x=10;x<231;x+=5)cv_rect(x,89,1,1,0x9c4f);
    for(int y=52;y<125;y+=4)cv_rect(120,y,1,1,0xac90);
    for(int i=0;i<4;i++){
        const char *label=((const char *const[]){"Broken & peak","Even & peak","Broken & space","Even & space"})[i];
        int x=i&1?228-text_w(&AF_TONO_LABEL,label):12,y=i<2?54:114;
        cv_bg=swap16(cv_px[y*240+x]);
        amb_text(x,y,label,0xffff,15);
    }
    cv_bg=ABG;
}
static const char *const flow_phase[]={"Opening","Build","Peak","Space","Landing","Return"};
static void flow_map_draw(void)
{
    int lo=4-clamp(flow.count,0,4),sel=clamp(4+flow.pick,lo,8);
    int wait=flow.pending==2,aim=flow.explore==FLOW_AIM;
    int moving=flow_moving() && sel==4 && !wait;
    flow_point_t chosen=aim?flow.aim:wait?flow.queued:flow_forecast(sel-4);
    char step[]={sel<4?'-':'+','0'+flow_abs(sel-4),0};
    const char *tag=wait?"NEXT":moving?"GO":aim?"AIM":sel==4?"NOW":step;
    const char *name=flow_phase[chosen.phase];
    const char *status=bono_scopes[bono_scope()];
    char mood[24];
    if(flow.explore || moving){
        str_cpy(mood,chosen.x< -2?"Broken":chosen.x<3?"Rolling":"Even",sizeof mood);
        str_cpy(mood+str_len(mood),chosen.y>=4?" & peak":chosen.y<=-3?" & space":" & steady",12);
        name=mood;
        status=moving?"Moving":aim?"Preview":"Live";
    }
    if(wait)status="Next bar";
    cv_bg=wait || moving || aim?0xfe72:sel==4?0x9635:TONO_ORANGE;
    tono_round(8,31,36,15,2,cv_bg);
    amb_text(26-text_w(&AF_TONO_LABEL,tag)/2,34,tag,0x10c3,4);cv_bg=ABG;
    cv_text(51,30,&AF_M,name,AINK);
    cv_text_r(230,33,&AF_TONO_LABEL,status,flow.explore || moving || wait?
              (TE_DARK?0xfe72:amb_accent_text(0)):ADIM,ABG);
    compass_field();
    uint8_t xy[18]={0},*px=xy,*py=xy+9;
    /* Anchor Now first. Give near neighbours precedence over remote ones. */
    for(int t=0;t<9;t++){
        int i=(t&1)?4+(t+1)/2:4-t/2;
        if(i<lo)continue;
        flow_point_t m=flow_forecast(i-4);
        int x=120+m.x*100/8,y=compass_y(m.y*100/8);
        /* Try nearby lanes on either side before moving farther away. */
        px[i]=x;py[i]=y;
        for(int n=0;n<60;n++){
            int u=x+(n&2?1:-1)*((n+2)/4)*13;
            if(u<16 || u>224 || (u<120)!=(x<120))continue;
            int v=y;
            if(n&1)v=y<89?(y<79?86:71):(y<97?106:90);
            int j=lo;
            while(j<9 && (j==i || flow_abs(u-px[j])>11 || flow_abs(v-py[j])>10))j++;
            if(j==9){px[i]=u;py[i]=v;break;}
        }
    }
    compass_smooth(xy,lo,fm1_ms);
    int now_x=px[4],now_y=py[4];
    if(moving){
        /* Match Tono's musical-time star glide to Bono's two downbeats. */
        flow_point_t old=flow.trail[0];
        int t=clamp((flow.age*65536+bono_bar_fraction(bono_time.phase))>>9,0,256);
        t=t*t*(768-2*t)/65536;
        int x=old.x*100/8,y=old.y*100/8;
        now_x=120+x+(flow.now.x*100/8-x)*t/256;
        now_y=compass_y(y+(flow.now.y*100/8-y)*t/256);
    }
    for(int i=lo+1;i<9;i++){
        int a=px[i-1],b=py[i-1],dx=px[i]-a,dy=py[i]-b;
        if(i==4)cv_line(a,b,now_x,now_y,0x9dd9);
        else if(i<4)cv_line(a,b,px[i],py[i],0x9dd9);
        else{
            int d=dx<0?-dx:dx,h=dy<0?-dy:dy;if(h>d)d=h;
            for(int j=0;j<d;j+=4)cv_rect(a+dx*j/d,b+dy*j/d,2,1,0xfe72);
        }
    }
    for(int i=lo;i<9;i++)if(i!=sel && i!=4)compass_dot(px[i],py[i],i-4,0);
    if(aim || (wait && flow.explore) || moving)explore_cursor(now_x,now_y,moving);
    if(sel!=4)compass_dot(px[sel],py[sel],sel-4,1);
    compass_star(now_x,now_y);
    int past=TE_DARK?0xae7a:RGB(48,89,106);
    amb_text(59,131,"Past",past,4);tono_disc(53,135,2,past);
    amb_text(114,131,"Now",AINK,3);
    explore_diamond(107,135,3,TE_DARK?0xff13:0xda44);
    explore_cross(107,135,4,AINK);
    int c=TE_DARK?0xfe73:RGB(147,82,0);
    amb_text(164,131,"Next",c,4);tono_disc(158,135,2,c);tono_disc(158,135,1,ABG);
}
static void flow_detail(void)
{
    static const char *const action[]={"Opening mix","Build the groove","Push the beat",
        "Let echoes ring","Settle the pulse","A phrase returns"};
    flow_point_t p=flow_forecast(flow.pick);
    amb_text(10,7,"Playing",ADIM,8);amb_text(66,7,flow_phase[flow.now.phase],AINK,18);
    amb_text(10,28,"Jump to",TE_DARK?amb_accent_text(0):RGB(160,58,11),8);
    amb_text(66,28,action[p.phase],AINK,26);
}
