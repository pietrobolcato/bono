/* SPDX-License-Identifier: GPL-3.0-only */
/* Four promises either side of the current pulse. The preview is read-only. */
static void flow_draw(void)
{
    if(ambr.page==7){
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
        return;
    }
    static const char *const phase[]={"Opening","Build","Peak","Space","Landing","Return"};
    flow_point_t chosen=flow.explore?flow.aim:flow_forecast(flow.pick);
    if(flow.explore)flow_aim(&chosen);
    uint16_t cold=amb_accent(1),warm=amb_accent(3);
    cv_bg=SCOPE_BG;
    amb_text(132,35,"Mix",SCOPE_INK,4);
    amb_text(161,35,bono_scopes[bono_scope()],SCOPE_INK,9);
    for(int i=0;i<28;i++){
        uint16_t ink=ux_mix(cold,TONO_ORANGE,i*100/27);
        cv_rect(8+i*8,54,8,37,ux_mix(ABG,ink,26));
        cv_rect(8+i*8,91,8,36,ux_mix(ABG,ink,13));
    }
    for(int i=10;i<231;i+=5)cv_rect(i,90,1,1,ADIM);
    for(int i=55;i<127;i+=5)cv_rect(120,i,1,1,ADIM);
    cv_bg=ABG;
    amb_text(11,58,"Peak",AINK,8);amb_text(199,58,"Peak",AINK,6);
    amb_text(11,86,"Broken",AINK,8);amb_text(194,86,"Even",AINK,6);
    amb_text(11,114,"Space",AINK,7);amb_text(194,114,"Space",AINK,6);
    int a=120+flow.now.x*8,b=90-flow.now.y*3;
    for(int dir=-1;dir<=1;dir+=2){
        int prev=a,row=b;
        for(int j=1;j<=4;j++){
            if(dir<0 && j>flow.count)break;
            flow_point_t p=flow_forecast(j*dir);
            int x=120+p.x*8,y=90-p.y*3;
            uint16_t ink=dir<0?cold:warm;
            if(dir<0)cv_line(prev,row,x,y,ink);
            else for(int i=0;i<24;i++)cv_rect(prev+(x-prev)*i/24,row+(y-row)*i/24,1,1,ink);
            cv_rect(x-1,y-1,3,3,ink);
            if(dir>0)cv_rect(x,y,1,1,ABG);
            prev=x;row=y;
        }
    }
    int pulse=8+amb_triangle(fm1_ms/80,24)/32;
    for(int j=pulse;j>1;j--){
        int len=pulse-j;
        uint16_t ink=ux_mix(ABG,warm,93-j*8);
        cv_rect(a-len,b-j+2,2*len+1,1,ink);cv_rect(a-len,b+j-2,2*len+1,1,ink);
    }
    cv_rect(a-6,b,13,1,AINK);cv_rect(a,b-6,1,13,AINK);cv_rect(a-1,b-1,3,3,AINK);
    if(flow.pick || flow.explore){
        int x=120+8*chosen.x,y=90-3*chosen.y;
        for(int i=-5;i<=5;i++){
            int v=5-(i<0?-i:i);
            cv_rect(x+i,y-v,1,1,TONO_ORANGE);cv_rect(x+i,y+v,1,1,TONO_ORANGE);
        }
    }
    amb_text(10,133,flow.explore?"Aim":flow.pick<0?"Past":flow.pick?"Next":flow.pending==2?"Queued":"Now",ADIM,7);
    if(flow.pick)amb_number(40,133,flow.pick<0?-flow.pick:flow.pick,AINK);
    amb_text(57,133,phase[flow.pending==2?flow.queued.phase:chosen.phase],AINK,8);
    if(!flow.explore && !flow.pick && flow.opening && amb_walk_value(0)){
        amb_text(121,133,"Move at",ADIM,10);
        amb_number(169,133,flow.opening+1,AINK);
    }else amb_text(121,133,flow.explore||flow.pick?"REC to go":flow.pending==2?"Next bar":flow.now.y>=4?"High energy":flow.now.y<0?"Low energy":"Mid energy",amb_accent_text(3),14);
}
