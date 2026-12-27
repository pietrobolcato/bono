/* SPDX-License-Identifier: GPL-3.0-only */
/* Fixed scale and x positions let players compare one phrase to another.
 * The plot previews the edit while the playback line follows the old bar. */
static void acid_draw(unsigned k)
{
    acid_line_t p=acid_shown(k);
    amb_display(49,75);
    uint16_t gold=amb_theme()?amb_accent(3):SCOPE_INK;
    int previous=0;
    for(unsigned i=0;i<16;i++){
        acid_hit_t h=acid_hit(p,i);
        int x=18+i*13,y=94-2*((int)h.note-48-amb.key);
        if(!(i&3))cv_rect(x,54,9,1,DISPLAY_GRID);
        if(!h.note)cv_rect(x,99,9,1,DISPLAY_GRID);
        else{
            if(h.slide && i)cv_line(x-4,previous+2,x,y+2,gold);
            if(h.slide && !i)cv_rect(x-3,y+2,3,1,gold);
            cv_rect(x,y,9,5,h.velocity>=96?TONO_ORANGE:DISPLAY_TRACE);
            if(h.velocity>=96)cv_rect(x+2,y-3,5,1,TONO_ORANGE);
        }
        if(song.playing && ambr.playhead_valid[k] && ambr.playhead[k]==i)cv_rect(x,104,9,2,SCOPE_INK);
        previous=y;
    }
    cv_rect(18,114,8,4,TONO_ORANGE);amb_text(30,111,"Accent",SCOPE_INK,6);
    cv_line(91,118,99,113,gold);amb_text(104,111,"Slide",SCOPE_INK,5);
    amb_text(173,111,"16 STEPS",SCOPE_INK,8);cv_bg=ABG;
    if(acid_overwrite(k))amb_text(10,132,"REC again to replace My grid",AQUEUE,34);
    else{
        int queued=acid_part[k].next.phrase;
        amb_text(10,132,queued?"Next bar":song.playing?"Live":"Ready",queued?AQUEUE:AINK,10);
        amb_text(89,132,bono_follows(k)?"Interplay: Follow":"Interplay: Free",AINK,18);
    }
}
