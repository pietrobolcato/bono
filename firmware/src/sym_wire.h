// SPDX-License-Identifier: GPL-3.0-only
#pragma once
/* USB-MIDI only. Private, stateless 15-byte SysEx, 7-bit data.
 * Direction and device are explicit. No flash, preset or update operations. */
enum { SW_QUERY=1, SW_RUN, SW_SYNC, SW_PARTS, SW_ANSWER, SW_LEAVE, SW_STOP, SW_DIALOGUE,
       SW_ID=16, SW_SCALE, SW_LANE, SW_NOTE, SW_STATE };
typedef struct {uint8_t start,mfr,s,y,id,op,d[8],end;} Wire;
static int valid_wire(const Wire*w,unsigned id){
    if(w->start!=240||w->mfr!=125||w->s!=83||w->y!=89||w->id!=id||w->end!=247)return 0;
    for(int k=0;k<8;k++)if(w->d[k]&128)return 0;
    return 1;
}
static Wire wire(unsigned id,unsigned op,int a,int b,int c,int d,int e,int f,int g,int h){
    Wire w={240,125,83,89,id,op,{a&127,b&127,c&127,d&127,e&127,f&127,g&127,h&127},247};return w;
}
static unsigned get14(const uint8_t*x){return x[0]+128u*x[1];}
static int steer(int error,int base){
    // Error in parts per 16384 of one bar. Correct over about 0.7 seconds.
    error=((error+8192)&16383)-8192;
    int trim=error*21;
    if(trim>base/30)trim=base/30;if(trim< -base/30)trim=-base/30;
    return base+trim;
}
