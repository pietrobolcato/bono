/* SPDX-License-Identifier: GPL-3.0-only */
static int zen_sin(unsigned phase){return SINE[phase&1023u]>>8;}
static int zen_abs(int x){return x<0?-x:x;}
#include "bono_grid_draw.h"

/* Keep the small Bono mark transparent. The grid has spare canvas rows.
 * Port reuses the first rows of the indexed image after developing them. */
enum { ZEN_MARK_W=42, ZEN_MARK_H=13, ZEN_MARK_PIX=ZEN_MARK_W*ZEN_MARK_H };
static void zen_wordmark(uint16_t *under)
{
    enum { W=ZEN_MARK_W,H=ZEN_MARK_H,X=6,Y=5 };
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        uint16_t *pixel=&cv_px[(Y+y)*240+X+x];
        under[y*W+x]=*pixel;*pixel=0;
    }
    tono_logo(X+1,Y+1,3,0,0xffff);
    /* Restore from the bottom up so the previous row is still the mask.
     * A one-pixel shadow keeps the white letters clear over bright tiles. */
    for(int y=H-1;y>=0;y--)for(int x=W-1;x>=0;x--){
        uint16_t *pixel=&cv_px[(Y+y)*240+X+x];
        if(!*pixel)*pixel=y && x && pixel[-241]?swap16(RGB(12,19,24)):under[y*W+x];
    }
}
#include "bono_port.h"

static void amb_draw_zen(void)
{
    if(ambr.zen_port){port_draw();return;}
    const grid_frame_t frame=grid_snapshot();
    _Static_assert(CV_MAX>=240*120+ZEN_MARK_PIX,"wordmark scratch fits grid");
    for(int top=0;top<240;top+=120){
        cv_begin(240,120,0);cv_oy=-top;
        grid_paint(&frame,top);
        cv_oy=0;
        if(!top)zen_wordmark(cv_px+240*120);
        cv_blit_cells(0,top);
    }
}
