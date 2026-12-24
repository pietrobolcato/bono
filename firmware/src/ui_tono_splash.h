/* SPDX-License-Identifier: GPL-3.0-only */
#include "tono_version.h"
#define TONO_INK RGB(37,39,38)
#define TONO_PAPER RGB(234,235,230)
#define TONO_ORANGE RGB(222,86,22)
enum { THEME_DIETER, THEME_TE_DARK, THEME_TE_LIGHT, THEME_COUNT };
static unsigned amb_theme(void);
static uint16_t amb_accent(unsigned n);
#define TE_DARK (amb_theme()==THEME_TE_DARK)
#define TE_LIGHT (amb_theme()==THEME_TE_LIGHT)
/* The theme stays fixed throughout a frame. Share these exact RGB565 inks
 * across drawing calls rather than emitting a theme test at every call site. */
typedef struct {
    uint16_t bg, ink, dim, line, selection, queue, scope_bg, scope_ink, grid, trace;
} tono_inks_t;
static const tono_inks_t tono_inks[THEME_COUNT] = {
    [THEME_DIETER] = {
        TONO_PAPER, TONO_INK, RGB(68,69,67), RGB(174,175,171), RGB(209,210,205),
        RGB(145,54,9), TONO_INK, TONO_PAPER, RGB(76,80,77), RGB(172,209,221)
    },
    [THEME_TE_DARK] = {
        RGB(22,22,24), RGB(244,241,230), RGB(191,190,184), RGB(76,76,80), RGB(52,52,55),
        TONO_ORANGE, TONO_INK, TONO_PAPER, RGB(76,80,77), RGB(172,209,221)
    },
    [THEME_TE_LIGHT] = {
        RGB(245,242,234), TONO_INK, RGB(68,69,67), RGB(174,175,171), RGB(209,210,205),
        RGB(145,54,9), RGB(237,238,236), TONO_INK, RGB(174,172,167), RGB(0,148,246)
    }
};
static const tono_inks_t *tono_frame_inks = &tono_inks[THEME_TE_DARK];
#define ABG (tono_frame_inks->bg)
#define AINK (tono_frame_inks->ink)
#define SPL_WRITE 800u
#define SPL_HOLD 900u

enum { TONO_ART_X = 31, TONO_ART_Y = 27, TONO_ART_W = 178, TONO_ART_H = 127 };
static uint8_t spl_anim;
static uint32_t tono_last_frame;

static void tono_round(int32_t x, int32_t y, int32_t w, int32_t h,
                       int32_t corner, uint16_t ink)
{
    int32_t row;
    for (row = 0; row < h; row++) {
        int32_t inset = corner - (row < h / 2 ? row : h - 1 - row);
        if (inset < 0) inset = 0;
        cv_rect(x + inset, y + row, w - 2 * inset, 1, ink);
    }
}

static uint16_t amb_primary_accent(void);
static void tono_disc(int x,int y,int r,uint16_t ink)
{
    int span=r;
    for(int j=0;j<=r;j++){
        while(span*span+j*j>r*r)span--;
        cv_rect(x-span,y+j,2*span+1,1,ink);
        if(j)cv_rect(x-span,y-j,2*span+1,1,ink);
    }
}
static void tono_boot_art(uint32_t ms,uint16_t paper,uint16_t ink,int mono)
{
    int t=(int)(ms/50u);
    cv_begin(TONO_ART_W,TONO_ART_H,paper);
    /* Four slipped horizontal cuts to a twelve-inch record. */
    int dark=TE_DARK&&!mono;
    uint16_t rim=mono?ink:dark?amb_accent(1):RGB(24,50,69);
    uint16_t groove=mono?ink:dark?RGB(43,74,89):RGB(112,148,168);
    uint16_t label=mono?ink:dark?amb_accent(2):RGB(208,44,112);
    uint16_t label2=mono?ink:dark?amb_accent(3):RGB(233,125,34);
    uint16_t sheen=mono?ink:dark?amb_accent(1):RGB(40,96,126);
    const int cx=84,cy=64;
    for(int h=-57;h<=57;h++){
        const int strip=h< -28?0:h<0?1:h<28?2:3;
        int f=clamp(t-3*strip,0,6);
        int x=cx+(strip%2?1:-1)*(6-f)*(6-f)*3/4,y=cy+h;
        if((h==-28&&t<7)||(h==0&&t<10)||(h==28&&t<13))continue;
        int span=57;
        while(span*span+h*h>57*57)span--;
        cv_rect(x-span,y,2*span+1,1,rim);
        if(__builtin_abs(h)>54)continue;
        while(span*span+h*h>54*54)span--;
        cv_rect(x-span,y,2*span+1,1,paper);
        int glint=h*(8-clamp(t,0,14))/14;
        for(int r=50;r>=20;r-=5){
            if(__builtin_abs(h)>r)break;
            while(span*span+h*h>r*r)span--;
            int inner=span;
            while(inner>0 && inner*inner+h*h>(r-2)*(r-2))inner--;
            for(int j=-1;j<=1;j+=2){
                int lit=__builtin_abs(j*span-glint)<__builtin_abs(h)*3/8;
                int w=span-inner+lit;
                cv_rect(x+(j>0?span+1-w:-span),y,w,1,lit?sheen:groove);
            }
        }
        if(__builtin_abs(h)>18)continue;
        while(span*span+h*h>18*18)span--;
        cv_rect(x-span,y,2*span+1,1,h<0?label:label2);
        if(__builtin_abs(h)<4)cv_rect(x-3,y,7,1,paper);
        if(h==0)cv_rect(x-18,y,37,1,paper);
    }
    int end=clamp(t-8,0,7);
    int x=158-end*5, y=85-end;
    int stem=154-end*2;
    /* Head comes down on the last chord. */
    tono_disc(154,30,9,ink);tono_disc(154,30,5,paper);tono_disc(154,30,2,ink);
    for(int w=3;w>0;w-=2){
        uint16_t color=w==3?paper:ink;
        for(int i=-w;i<=w;i++)cv_line(154+i,39,stem+i,66,color);
        cv_line_t(stem,66-w,x,y-w,color,2*w+1);
    }
    cv_line_t(x+3,y-3,x-6,y+6,paper,10);cv_line_t(x+3,y-3,x-6,y+6,ink,7);
    cv_line_t(x,y,x-5,y+5,mono?paper:amb_primary_accent(),3);
    cv_blit(TONO_ART_X,TONO_ART_Y);
}
/* Original 119 x 33 wordmark. Every size uses these same chamfered shapes. */
static void tono_logo(int x,int y,int divisor,uint16_t paper,uint16_t ink)
{
    static const uint8_t shapes[][6]={
        {0,0,6,33,0,1}, {0,0,26,18,5,1}, {6,5,13,8,3,0},
        {0,14,28,19,5,1}, {6,19,15,9,3,0},
        {31,9,25,24,7,1}, {37,15,13,12,4,0},
        {64,9,23,24,6,1}, {70,15,11,22,3,0},
        {64,9,6,24,0,1}, {81,19,6,14,0,1},
        {94,9,25,24,7,1}, {100,15,13,12,4,0}
    };
    for(unsigned i=0;i<NELEM(shapes);i++){
        const uint8_t *s=shapes[i];
        int round=divisor/2,left=(s[0]+round)/divisor,top=(s[1]+round)/divisor;
        int width=(s[0]+s[2]+round)/divisor-left;
        int height=(s[1]+s[3]+round)/divisor-top;
        tono_round(x+left,y+top,width,height,(s[4]+round)/divisor,s[5]?ink:paper);
    }
}
static void tono_wordmark(uint16_t paper, uint16_t ink)
{
    cv_begin(240, 72, paper);
    tono_logo(61,7,1,paper,ink);
    cv_text_in(0, 43, 240, &AF_TONO_LABEL, "v" TONO_RELEASE_VERSION, ink, paper);
    cv_text_in(0, 58, 240, &AF_TONO_LABEL, "FM1 DUB AND BREAKS", ink, paper);
    cv_blit(0, 163);
}

static void tono_boot_frame(int first)
{
    int mono = ux.mono || settings.palette == UI_BW_INDEX;
    tono_frame_inks=&tono_inks[amb_theme()];
    uint16_t paper = mono ? T_BG : ABG;
    uint16_t ink = mono ? T_TEXT : AINK;
    if(first){cv_oy=0;lcd_fill(0,0,240,240,paper);}
    tono_boot_art(tono_last_frame,paper,ink,mono);
    if(first)tono_wordmark(paper,ink);
    lcd_sync();
}

static void draw_splash(void)
{
    tono_last_frame = spl_anim && !(ui_prefs & PREF_ANIM_OFF) ? 0u : SPL_WRITE;
    tono_boot_frame(1);
}

static void splash_write(uint32_t ms)
{
    if (!spl_anim || (ui_prefs & PREF_ANIM_OFF) || tono_last_frame == SPL_WRITE)
        return;
    ms -= ms % 50u; /* Absolute frame index avoids accumulating display latency. */
    if (ms <= tono_last_frame)
        return;
    tono_last_frame = ms < SPL_WRITE ? ms : SPL_WRITE;
    tono_boot_frame(0);
}
