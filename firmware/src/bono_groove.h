/* SPDX-License-Identifier: GPL-3.0-only */
/* Each layer chooses its own phrase bank. No dispatch on the current preset. */
#include "bono_scores.h"
static int ride_sliced(unsigned k)
{
    unsigned g=amb_controls.groove[k];
    return amb.layer[k].generated && g && g<BONO_GRID && bono_lanes[g-1].sliced &&
        !bono_starting_voice(k)->patch;
}
/* Expand the generated LZ4 block once before playback. The packer verifies
 * all tokens, including overlapping runs, against the original score. */
static unsigned bono_run_length(const uint8_t **src,unsigned length)
{
    if(length==15){
        unsigned more;
        do{more=*(*src)++;length+=more;}while(more==255);
    }
    return length;
}
static void bono_unpack(const uint8_t *in,const uint8_t *end,uint8_t *out)
{
    while(in<end){
        unsigned command=*in++;
        unsigned literals=bono_run_length(&in,command>>4);
        while(literals--)*out++=*in++;
        if(in==end)break;
        unsigned distance=in[0]+256u*in[1];
        in+=2;
        unsigned repeat=4+bono_run_length(&in,command&15);
        const uint8_t *match=out-distance;
        while(repeat--)*out++=*match++;
    }
}
static void bono_init_scores(void)
{
    /* Borrow the still empty token buffer for the low plane. Forward
     * expansion cannot overwrite a high byte until it has been consumed. */
    uint8_t *p=(uint8_t *)bono_phase;
    bono_unpack(bono_timing,bono_timing+sizeof bono_timing,p);
    memcpy(bono_token,p,sizeof bono_token);
    unsigned sum=0;
    for(unsigned i=0;i<sizeof bono_token;i++){
        sum+=bono_token[i]+256u*p[sizeof bono_token+i];
        bono_phase[i]=sum;
    }
    bono_unpack(bono_packed_tokens,bono_packed_tokens+sizeof bono_packed_tokens,bono_token);
}
/* Merge attacks from two neighbouring phrase banks, retaining the timing and
 * automation of the home part. Indices address the expanded score. */
struct bono_bar_reader {
    unsigned next_phase;
    uint16_t next[3],end[3];
    uint8_t bank[3],part,split,printed;
    int8_t shift,push;
};
static struct bono_cursor {
    uint32_t bar;
    uint16_t reply,kick,snare;
    struct bono_bar_reader score;
    uint8_t source,source_bar,other_bar,stagger,next_reply,keys[8],original[8],count;
} bono_cursor[4];
static struct {uint32_t phase,bar;uint8_t boundary;} bono_time;

static unsigned flow_opening(void)
{
    unsigned length=0;
    for(unsigned k=0;k<4;k++){
        unsigned g=amb_controls.groove[k];
        if(g>=BONO_SILVER && acid_active(k))length=96;
        if(g && g<BONO_GRID && amb_controls.motion[k]==45 && bono_lanes[g-1].bars>length)
            length=bono_lanes[g-1].bars;
    }
    return length;
}
static unsigned bono_source(unsigned k)
{
    return amb.layer[k].generated && amb.layer[k].mode!=AMB_ARP ? amb_controls.groove[k] : 0;
}
/* The low bits keep the original Take/Body/Break values in saved songs. */
enum { BONO_FOLLOW = 4 };
static unsigned bono_section(unsigned k){return amb_controls.section[k]&3u;}
static int bono_follows(unsigned k){return (amb_controls.section[k]&BONO_FOLLOW)!=0;}
static int bono_conducted(unsigned k)
{
    if(!amb.layer[k].generated || bono_source(k))return 0;
    return amb_play_mode(k)!=AMB_ARP || amb_arp_switch(k,ROUTE_ARP_TIMING,amb_controls.arp[k].layer_time);
}
static void bono_release(unsigned k)
{
    struct bono_cursor *c=&bono_cursor[k];
    while(c->count)trk_note_off(&trk[k],c->keys[--c->count]);
}
#include "bono_deck_control.h"
static void bono_reset(void)
{
    deck.send=deck.request=deck.throwing=deck.fill=deck.armed=deck.roll=deck.drop=0;
    deck.echo=deck.kit=0;
    ride_phase=ride_kick=0;
    voices.fade=voices.rise=0;
    for(unsigned k=0;k<4;k++){
        ride_t *r=ride+k;
        if(ambr.last_play)r->next=0;
        r->shot=r->heard=0;r->extras=0;
    }
    memset(deck.gain,0,sizeof deck.gain);
    for(unsigned k=0;k<4;k++)bono_release(k);
    memset(&space,0,sizeof space);
    memset(bono_heads,0,sizeof bono_heads);
    memset(bono_cursor,0,sizeof bono_cursor);memset(&bono_time,0,sizeof bono_time);
    bono_time.boundary=1;memset(bono_offset,0,sizeof bono_offset);
    memset(bono_mix.arrival_end,0,sizeof bono_mix.arrival_end);
}
/* The opening uses the authored arrangement, including its breakdown. In a
 * continuing session, choose complete interior four-bar phrases together.
 * A layer with zero motion repeats its full authored arrangement. */
static unsigned bono_phrase_bar(unsigned k,unsigned source,uint32_t bar)
{
    unsigned bars=bono_lanes[source-1].bars,motion=amb_controls.motion[k];
    if(bono_section(k)==1)return (bars==96?32:4)+(bar%4);
    if(bono_section(k)==2)return (bars==96?52:16)+(bar%4);
    /* Keep regular four/eight bar phrases across the handoff. The long
     * banks have a hollow bridge and a much later, firmer dance section. */
    if(flow.serial && flow_change()>=2 && !travel.ready && bono_scope()!=BONO_SOUNDS &&
       !(flow.blocked&(1u<<k)) && motion && !(amb_sound_locks()&(1u<<k))){
        unsigned w=flow.now.window;
        if(bars==96){
            unsigned start=w==1 && (bar&8)?48:w==2?64:24+((bar>>1)&8);
            if((source-1)/4==5 && flow.now.x>=6)start=64;
            return start+(bar&7);
        }
        return ((bar&4)?8:w==2?12:w==1?4:12)+(bar&3);
    }
    if((bar<bars && motion==45) || !motion || (amb_sound_locks()&(1u<<k)))return bar%bars;
    unsigned elapsed=bar>=bars?bar-bars:bar,group=elapsed/4;
    if(bars==96){
        /* Develop in eight-bar phrases with a shared break every sixth phrase. */
        unsigned turn=elapsed/8,h=amb_hash(amb.policy.seed+turn*311u);
        unsigned block=(h>>16)%100<motion?1+h%10:1+turn%10;
        if(block==6)block=7;
        return 8*(turn%6==4?6:block)+(elapsed&7);
    }
    unsigned hash=amb_hash(amb.policy.seed+group*311u);
    unsigned phrase=group%3;
    if((hash>>16)%100<motion)phrase=hash%3;
    return 4+4*phrase+(elapsed&3);
}
static int flow_is_running(void){return flow.serial!=0;}
/* A coarse count, never a second sequencer. For written parts, read the
 * upcoming bar's interval in the score directory, including silent bars.
 * Hand-played parts contribute the most recent grid. */
static int port_density(void)
{
    unsigned hits=0;
    for(unsigned k=0;k<4;k++){
        if(!amb.layer[k].level || amb.layer[k].base[P_MUTE] ||
           (ambr.solo>=0 && (unsigned)ambr.solo!=k))continue;
        unsigned g=bono_source(k);
        if(g && g<BONO_GRID){
            unsigned j=bono_cell_index(bono_lanes[g-1].offset+bono_phrase_bar(k,g,bono_time.bar));
            hits+=(bono_bar_index(j+1)-bono_bar_index(j)+1)/2;
        }else if(g>=BONO_SILVER && !flow.serial)hits+=acid_score(g,bono_time.bar).density;
        else if(ambr.recent_valid[k])
            for(int j=0;j<16;j++)hits+=ambr.recent[k][j]!=0;
    }
    return hits<8?-4:hits>=20?5:0;
}
static unsigned bono_drum_lane(unsigned n)
{
    return n==36?0:n==38 || n==37?1:n==42 || n==46?2:3;
}
static unsigned bono_cross_at(unsigned part,unsigned n)
{
    static const uint8_t threshold[]={4,2,1,4};
    return !part?threshold[bono_drum_lane(n)]:part==1?3:4;
}
/* Negative positions open space around the root and the backbeat. */
static int bono_sparse(int shift,unsigned part,unsigned n,unsigned step)
{
    if(shift>=0)return 1;
    unsigned slot=step&15;
    if(!part){
        switch(bono_drum_lane(n)){
        case 0:return shift==-1 || (slot&7)==0;
        case 1:return slot==12 && (shift==-1 || (step&16));
        case 2:return slot==6 || slot==14;
        default:return !slot;
        }
    }
    if(part==1)return shift==-1 || slot<2;
    return part==3 || (!(step&16) && slot<5);
}
/* Ignore a detent until it actually changes this part. Held pad/sub notes
 * must survive a turn that only hands the hats to the neighbouring groove. */
static int bono_score_shift(unsigned part,int shift)
{
    if(shift>=16){
        static const uint8_t entry[]={0,4,6,12};
        unsigned section=(unsigned)shift/16;
        if(((unsigned)shift&15)>=entry[part])return section*16;
        if(section>1)return (section-1)*16;
        shift=15;
    }
    if(shift<0)return part==3 || (part==1 && shift==-1)?0:shift;
    /* Once the first two swaps establish the new groove, keep a shared
     * rhythmic foundation under the moving stabs until the next section. */
    if(shift>=8 && shift<16 && part<2)return 8;
    unsigned base=(unsigned)shift&~3u,split=(unsigned)shift%4;
    if(!part)return base+(split>2?2:split);
    return base+(part==1 && split==3?4:0);
}
static int bono_printed_bar(unsigned k,unsigned bar)
{
    const amb_layer_t *l=&amb.layer[k];
    return l->role==4 && (!l->patch || ((amb_controls.swap[k]&BONO_KIT_FILL) && (bar&3)!=3));
}
/* A distant destination has a four-bar call and reply shared by the band.
 * Each part borrows relative to its own groove. No factory song is consulted. */
static unsigned bono_section_bank(unsigned home,unsigned part,unsigned section,unsigned bar)
{
    unsigned colour=amb_hash(amb.policy.seed)%3;
    unsigned offset=1+(colour+section-1)%3;
    unsigned reply=1+(colour+section)%3;
    /* The neighbouring groove changes the pulse family: straight, broken,
     * half-time, sliced. Introduce it first and let the seed choose the reply. */
    if(section==1){offset=1;reply=2+(colour&1);}
    if(section>=2){
        /* Let the kit and bass settle into the same family for six bars.
         * The last pair trade an answer before the next long downbeat. */
        unsigned phase=bar&7;
        if(part==3 || phase<6)return (home+offset)&3;
        return (home+(part==2 || phase==7?reply:offset))&3;
    }
    unsigned beat_bar=bar&3;
    if(part==2)return (home+(beat_bar<2?reply:offset))&3;
    if(part!=3 && beat_bar==3)return (home+reply)&3;
    return (home+offset)&3;
}
static unsigned bono_donor_bar(unsigned k,unsigned source,unsigned bar,int shift)
{
    unsigned written=bono_phrase_bar(k,source,bar);
    if(bono_section(k) || shift<=0)return written;
    /* The borrowed kick or sub carries the pulse across the home breakdown.
     * At home the opening and its authored rests still play in full. */
    if(shift<16 && ((source-1)%4>=2 || source==bono_source(k)))return written;
    if(shift>=8 && shift<16 && (source-1)%4<2)return 8+(bar&3);
    /* Borrow interior bars while keeping their order within each phrase. */
    return written<4?4+written:4+(written-4)%12;
}
static void bono_reader_open(struct bono_bar_reader *r,unsigned k,unsigned source,unsigned bar)
{
    unsigned part=(source-1)%4,home=(source-1)/4;
    int shift=bono_score_shift(part,amb_controls.groove_shift[k]);
    unsigned offset=shift>0?(unsigned)shift/4:0;
    r->bank[0]=offset?(home+offset)%4:home;r->bank[1]=(home+offset+1)%4;r->bank[2]=home;
    r->split=shift>0?(unsigned)shift%4:0;r->shift=shift;r->part=part;
    if(shift>=16){
        r->bank[0]=bono_section_bank(home,part,(unsigned)shift/16,bar);
        r->bank[1]=bono_section_bank(home,part,(unsigned)shift/16,(bar&~3u)+((bar&3)==3?0:3));
        r->split=part==0?1+((bar>>1)&1):0; /* hats throughout, then the answering snare */
    }
    /* On the first bar the new hats answer the outgoing kick. Keep
     * recorded full-kit slices intact until the downbeat of bar two. */
    if(!part && !shift && flow.stage==2 && flow.incoming[k] && !(flow.blocked&(1u<<k))){
        r->bank[0]=(flow.incoming[k]-1)/4;r->bank[1]=home;r->split=1;
    }
    r->next_phase=0;r->push=0;
    r->printed=bono_printed_bar(k,bar);
    for(unsigned i=0;i<3;i++){
        if((i==1 && !r->split) || (i==2 && r->bank[0]==home)){r->next[i]=r->end[i]=0;continue;}
        unsigned lane=4*r->bank[i]+part;
        unsigned picked=i==2?bono_phrase_bar(k,lane+1,bar):bono_donor_bar(k,lane+1,bar,shift);
        unsigned index=bono_cell_index(bono_lanes[lane].offset+picked);
        r->next[i]=bono_bar_index(index);r->end[i]=bono_bar_index(index+1);
    }
}
/* Offer the choice on a recorded drum part and when Travel borrows one. */
static int bono_can_fill(unsigned k,unsigned patch)
{
    unsigned source=bono_source(k);
    if(!patch || amb.layer[k].role!=4 || !source || source>=BONO_GRID || (source-1)%4)return 0;
    unsigned lane=source-1;
    int shift=bono_score_shift(0,amb_controls.groove_shift[k]);
    if(shift>=16){
        for(unsigned bar=0;bar<4;bar++)
            if(bono_lanes[4*bono_section_bank(lane/4,0,(unsigned)shift/16,bar)].sliced)return 1;
        return 0;
    }
    unsigned bank=(lane/4+(shift>0?(unsigned)shift/4:0))%4;
    return bono_lanes[lane].sliced || bono_lanes[4*bank].sliced ||
           (shift>0 && shift%4 && bono_lanes[4*((bank+1)%4)].sliced);
}
/* Shift the score deadline, not the audio. Kick, backbeat, automation
 * and recorded slices always stay on their original clock. */
static unsigned ride_due(struct bono_bar_reader *r,unsigned stream)
{
    unsigned i=r->next[stream];
    unsigned pos=bono_phase[i];
    if(r->push){
        unsigned code=bono_gesture(i).code;
        if(code>=128 && bono_drum_lane(code&127)>=2){
            /* Do not let a late hat push a following kick or automation. */
            int end=i+1<r->end[stream]?bono_phase[i+1]:65535;
            pos=clamp((int)pos-r->push*256,0,end);
        }
    }
    return pos;
}
/* Return the next audible or automation event at/before phase, or -1. */
static int bono_reader_next(struct bono_bar_reader *r,unsigned phase,unsigned bar,unsigned *bank)
{
    if(!r->split && r->bank[0]==r->bank[2] && r->shift>=0){
        while(r->next[0]<r->end[0] && ride_due(r,0)<=phase){
            unsigned idx=r->next[0]++,code=bono_gesture(idx).code;*bank=r->bank[0];
            if((code>=125 && code<=127) || ((code==124)==(r->printed && bono_lanes[*bank*4+r->part].sliced)))return idx;
        }
        /* Like the merged reader, remember the next deadline in RAM.
         * The score need not touch flash again between two attacks. */
        r->next_phase=r->next[0]<r->end[0]?ride_due(r,0):65536;
        return -1;
    }
    /* Most control ticks fall between attacks. Keep the earliest pending
     * phase so three flash streams need only be scanned when one is due. */
    if(phase<r->next_phase)return -1;
    for(;;){
        unsigned stream=0,limit=65536;
        for(unsigned i=0;i<3;i++)if(r->next[i]<r->end[i]){
            unsigned at=ride_due(r,i);
            if(at<limit){stream=i;limit=at;}
        }
        r->next_phase=limit;
        if(limit>phase)return -1;
        unsigned idx=r->next[stream]++,code=bono_gesture(idx).code;
        *bank=r->bank[stream];
        if(code>=125 && code<=127){
            if(stream==2 || (!stream && r->bank[0]==r->bank[2]))return idx;
            continue;
        }
        if(stream==2)continue;
        unsigned lane=4*(*bank)+r->part;
        int sliced=r->printed && bono_lanes[lane].sliced;
        if((code==124)!=sliced)continue;
        unsigned n=code&127;
        /* Recorded break slices contain kick, snare and hats together. */
        unsigned at=(!r->part && r->printed &&
            (bono_lanes[4*r->bank[0]].sliced || bono_lanes[4*r->bank[1]].sliced))?4:bono_cross_at(r->part,n);
        if((r->split>=at)!=(stream==1))continue;
        /* Leave the end of the call and the start of the reply open for echo.
         * Release and automation events keep their written timing. */
        if(r->shift>=16 && r->part==2 && code>=128 &&
           (((bar&3)==1 && limit>=49152) || ((bar&3)==2 && limit<8192)))continue;
        if((code==124 || code>=128) && !bono_sparse(r->shift,r->part,n,bar*16+(limit>>12)))continue;
        return idx;
    }
}
/* Give the kit a second two-bar groove. Keep the player's hats, slices and
 * ghost strokes. Only the main kick and snare move into the new pocket. */
static unsigned bono_kit_pocket(unsigned k,unsigned source,unsigned bar,unsigned lane)
{
#ifdef SYM_DEVICE
// SPDX-License-Identifier: GPL-3.0-only
// Keep kit, slices, hats, soft strokes and note-offs. Borrow a strong
// accent from the partner's last phrase, keeping the downbeat anchored.
    if(duet.bar.pocket &&  amb_walk_value(0) && !bono_section(k) &&
       amb.layer[k].role==4 && amb.layer[k].patch && !(amb_sound_locks()&(1u<<k)) &&
       !(amb_controls.swap[k]&BONO_KIT_FILL)){
        unsigned seat=duet.bar.pocket-1;
        if(lane)return duet.bar.guide.y<=-3?0:duet.bar.guide.x<0?0x1010:0x0100;
        if(duet.bar.guide.y<-3)return 1u | (1u<<(9+(seat%3)));
        unsigned early=duet.bar.guide.x<0?6:7;
        unsigned late=9+seat%3;
        return 1u | (1u<<late) | ((bar&1)?(1u<<early):0u) |
               ((bar&3)==3 && duet.bar.guide.y>=1?1u<<14:0);
    }
#endif
    int shift=amb_controls.groove_shift[k];
    if(shift>=6 && shift<20 && !lane && !bono_section(k) && amb.layer[k].role==4){
        /* A borrowed breakdown can lose the low pulse before the next
         * layer arrives. A recorded slice already carries its own kick. */
        struct bono_bar_reader r;bono_reader_open(&r,k,source,bar);
        unsigned bank;int i;
        while((i=bono_reader_next(&r,65535,bar,&bank))>=0){
            unsigned code=bono_gesture(i).code;
            if(code==124 || code==164)return 0;
        }
        return (bar&1)?0x0401:0x0101;
    }
    if(shift<20 || bono_section(k) || amb.layer[k].role!=4 ||
       !amb.layer[k].patch || (amb_controls.swap[k]&BONO_KIT_FILL) ||
       (shift<28 && (bar&3)<2))return 0;
    static const uint16_t kicks[][2]={
        {0x0481,0x8441}, /* broken two-step */
        {0x0441,0x5081}, /* half-time dub */
        {0x1101,0x1141}, /* a steadier three-kick pulse */
    };
    unsigned family=(amb_hash(amb.policy.seed+source)+(unsigned)shift/20)%3;
    if(!lane)return kicks[family][bar&1];
    if(family==1)return 0x0100;
    return family==0 && (bar&3)==3?0x2010:0x1010;
}
static int bono_replaced_hit(unsigned code,unsigned value,unsigned kick,unsigned snare)
{
    return value>=65 && ((kick && code==128+36) ||
                         (snare && (code==128+37 || code==128+38)));
}
static unsigned bono_reply_velocity(unsigned part,unsigned slot)
{
    return part==1?(slot<4?107:94):(slot<5?74:63);
}
/* A scored sub or chord can trade a short answer with the other voices.
 * Both draw on the same eight-bar harmony. The player's edited grid, arp
 * and the authored Break keep their own timing. */
static unsigned bono_reply_mask(unsigned k,unsigned source,unsigned bar)
{
    static const uint16_t bass[]={0x4149,0x2491,0x4849,0x2445};
    static const uint16_t stabs[]={0x4490,0x2244,0x4884,0x1288};
    int shift=amb_controls.groove_shift[k];
    unsigned part=(source-1)%4;
    if(shift<12 || (part!=1 && part!=2) || bono_section(k)==2 ||
       !amb_pitched(&amb.layer[k]) || amb.layer[k].role==6)return 0;
    if(shift<24 && (bar&3)!=(part==1?3:2))return 0;
    if(shift>=24 && shift<36 && !((bar/2+part)&1))return 0;
    if(shift>=36 && (bar&3)==(part==1?2:0))return 0;
    unsigned variation=(amb_hash(amb.policy.seed+source+k)+bar/4+(unsigned)shift/16)&3;
    if(shift>=24 && part==2 && (bar&7)==7)
        return (stabs[variation]&0x007f) | 0x0080; /* short send, then space for the downbeat */
    return part==1?bass[variation]:stabs[variation];
}
/* Draw pitches from the next two bars of the donor phrase. Keep the root
 * on accented bass hits and let the higher voice answer on the offbeat. */
static unsigned bono_reply_pitch(unsigned k,unsigned source,unsigned bar,unsigned slot)
{
    unsigned part=(source-1)%4,section=(unsigned)amb_controls.groove_shift[k]/16+1;
    unsigned bank=bono_section_bank((source-1)/4,part,section,bar);
    unsigned pos=bono_lanes[bank*4+part].offset+4+(bar&3);
    uint8_t notes[4];unsigned count=0;
    for(unsigned i=bono_bar_index(pos);i<bono_bar_index(pos+2) && count<4;i++){
        unsigned code=bono_gesture(i).code;
        if(code<128)continue;
        unsigned n=code&127,j=0;
        while(j<count && notes[j]!=n)j++;
        if(j==count)notes[count++]=(uint8_t)n;
    }
    if(!count)return 0;
    unsigned which=slot?(slot/4+(bar&1))%count:0;
    if(part==1 && (slot==0 || slot==8))which=0;
    int note=(int)notes[which]+(int)((amb.key+18-bono_keys[bank])%12)-6;
    note=clamp(note,1,127);
    if(part==2 && note>=48 && note<72 && bono_phrase_note(k,note,bar)<55)note+=12;
    return note;
}
static unsigned bono_score_hits(unsigned k,unsigned source,unsigned bar)
{
    static struct bono_hit_cache {uint32_t bar;uint16_t bits;uint8_t source,printed,section,motion,locked,swap;int8_t shift;uint32_t seed;} cache[4];
    unsigned printed=bono_printed_bar(k,bar),locked=!!(amb_sound_locks()&(1u<<k));
    if(cache[k].swap!=amb_controls.swap[k] || cache[k].source!=source || cache[k].bar!=bar || cache[k].printed!=printed ||
       cache[k].shift!=amb_controls.groove_shift[k] || cache[k].seed!=amb.policy.seed ||
       cache[k].motion!=amb_controls.motion[k] || cache[k].locked!=locked || cache[k].section!=bono_section(k)){
        struct bono_bar_reader r;bono_reader_open(&r,k,source,bar);
        unsigned kick=(source-1)%4?0:bono_kit_pocket(k,source,bar,0);
        unsigned snare=kick?bono_kit_pocket(k,source,bar,1):0;
        unsigned bank,bits=kick|snare;int idx;
        while((idx=bono_reader_next(&r,65535,bar,&bank))>=0){
            unsigned code=bono_gesture(idx).code;
            if(bono_replaced_hit(code,bono_gesture(idx).value,kick,snare))continue;
            if(code>=128 || code==124)bits|=1u<<(bono_phase[idx]>>12);
        }
        unsigned reply=bono_reply_mask(k,source,bar);
        if(reply && bono_reply_pitch(k,source,bar,0))bits=reply;
        cache[k]=(struct bono_hit_cache){bar,bits,source,printed,bono_section(k),amb_controls.motion[k],locked,amb_controls.swap[k],amb_controls.groove_shift[k],amb.policy.seed};
    }
    return cache[k].bits;
}
/* Rotate a written part within its own sixteen steps. Drums move by voice,
 * so early positions leave the kick exactly where the player placed it. */
static unsigned bono_grid_slot(int shift,unsigned part,unsigned n,unsigned step)
{
    if(shift<=0)return step;
    if(shift>=16){
        shift=bono_score_shift(part,shift);
        if(shift>=16){
            unsigned section=(unsigned)shift/16,bar=step/16,beat=(step>>2)&3,within=step&3;
            /* Reorder the player's own beats. Keep the first kick and move a
             * later kick or snare into a pickup on alternate bars. */
            static const uint8_t beat_order[3][4]={{0,2,3,1},{0,3,1,2},{0,2,1,3}};
            /* Hold two bars long enough to recognise the player's groove.
             * Keep the opening kick/sub with the downbeat and let the second
             * half answer it. Upper parts can rearrange the whole phrase. */
            if((part==1 || (!part && bono_drum_lane(n)<2)) && (bar&3)<2){
                if(beat<2)return step;
                unsigned from=(bar&1)?5-beat:beat;
                unsigned move=((bar&1) && (part==1 || bono_drum_lane(n)==1))?2:0;
                return (step&~15u)+4*from+((within+move)&3);
            }
            unsigned variation=(section+(bar&3)/2)%3;
            unsigned from=beat_order[variation][beat];
            if(!part){
                unsigned lane=bono_drum_lane(n);
                if(lane==2)within=(within+1+(bar&1))&3;
                else if(beat && (lane==1 || (bar&1)))within=(within+2)&3;
                if(lane==1 && !(bar&2)){
                    if(beat&1)return step;
                    from=beat;
                }
            }else if(part!=3 && (beat || (bar&1)))within=(within+(part==2?2:1))&3;
            return (step&~15u)+4*from+within;
        }
    }
    unsigned threshold=bono_cross_at(part,n);
    if((unsigned)shift<threshold)return step;
    static const uint8_t rotations[]={1,3,6,2};
    unsigned offset=rotations[(shift/4)%4]+(unsigned)(shift%4>=threshold);
    return (step&~15u)|((step+offset)&15u);
}
static unsigned bono_drum_grid(unsigned k,unsigned step)
{
    static const uint8_t notes[]={36,38,42,50};
    int shift=amb_controls.groove_shift[k];
    unsigned hits=0;
    for(unsigned i=0;i<4;i++){
        unsigned slot=bono_grid_slot(shift,0,notes[i],step)&15;
        if((amb.layer[k].drums[i]&(1u<<slot)) && bono_sparse(shift,0,notes[i],step))hits|=1u<<i;
    }
    return hits;
}
static int bono_anchor_hit(unsigned k,unsigned source,unsigned step)
{
    const amb_layer_t *l=&amb.layer[k];
    if(source>=BONO_ACID)return acid_rank(step)<acid_current(k).density;
    if(source && source!=BONO_GRID)return (bono_score_hits(k,source,step/16)>>(step&15))&1u;
    if(!l->generated || source==BONO_GRID){
        if(l->role==4)return bono_drum_grid(k,step)!=0;
        unsigned speed=amb_routed(k,ROUTE_SPEED,l->speed,0,3);
        return !(step% (1u<<speed)) && bono_sparse(amb_controls.groove_shift[k],bono_part(k),0,step) &&
               l->notes[bono_grid_slot(amb_controls.groove_shift[k],bono_part(k),0,step>>speed)&15];
    }
    int shift=amb_controls.groove_shift[k];
    if(!bono_sparse(shift,bono_part(k),42,step))return 0;
    step=bono_grid_slot(shift,bono_part(k),42,step);
    if(!bono_conducted(k))return !(step% (1u<<amb_routed(k,ROUTE_SPEED,l->speed,0,3)));
    amb_participation_t parts[4];amb_participation(parts,step);
    return (amb_policy_events(&amb_layer_score(k)->policy,step,parts)>>k)&1u;
}
static int bono_allow_hit(unsigned k,unsigned step,unsigned style)
{
    switch(style){
    case AMB_BAR_RELAY:return ((step/16)&3)==k;
    case AMB_SPARSE_TALK:if((step+k)%3u)return 0;
        /* fall through */
    case AMB_COMPLEMENT:
        for(unsigned j=0;j<4;j++){
            if(j==k || (ensemble_stop_mask&(1u<<j)) || amb.layer[j].base[P_MUTE] ||
               ambr.handoff[j] || (ambr.solo>=0 && (unsigned)ambr.solo!=j))continue;
            unsigned source=bono_source(j);
            if(source && bono_follows(j) && (j>k || (style==AMB_SPARSE_TALK && (step+j)%3u)))continue;
            if(bono_anchor_hit(j,source,step))return 0;
        }
        return 1;
    case AMB_SWELL_REST:return (step/16)%12u<8 && amb_hash(amb_layer_score(k)->policy.seed+step*131u+k*3907u)%100u<amb_triangle(step/4,48);
    default:return 1;
    }
}
#include "bono_layer_clock.h"
static void bono_note_event(unsigned k,unsigned original,unsigned note,unsigned velocity)
{
    struct bono_cursor *c=&bono_cursor[k];
    unsigned i=0;
    while(i<c->count && c->original[i]!=original)i++;
    if(!velocity){
        if(i<c->count){
            trk_note_off(&trk[k],c->keys[i]);
            --c->count;c->keys[i]=c->keys[c->count];c->original[i]=c->original[c->count];
        }
        return;
    }
    if(ride[k].kind){
        velocity=ride_hit(k,&note,velocity);
        if(!velocity)return;
    }
    if(i==c->count){
        if(i==NELEM(c->keys)){trk_note_off(&trk[k],c->keys[0]);i=0;}
        else c->count++;
        c->keys[i]=(uint8_t)note;c->original[i]=(uint8_t)original;
    }
    if(c->keys[i]!=note){trk_note_off(&trk[k],c->keys[i]);c->keys[i]=(uint8_t)note;}
    if(trk[k].engine==ENGI_VOICE && formant_opera(&trk[k]))
        opera[k].next_duration=FS*60u/amb.global[G_BPM]*(bono_part(k)==3?4:1);
    trk_note_on(&trk[k],note,velocity);
}
/* Exact 16-bit bar phase without a software 64-bit divide in each
 * control tick. At 44.1 kHz the numerator for each byte fits in 32 bits. */
static unsigned bono_bar_fraction(unsigned time)
{
    const unsigned period=FS*240u;
    unsigned hi=(time<<8)/period;
    unsigned rem=(time<<8)-hi*period;
    return (hi<<8)+((rem<<8)/period);
}
#include "bono_space.h"
static void bono_tick(unsigned frames)
{
    const unsigned period=FS*240u;
    unsigned advance=frames*(unsigned)amb.global[G_BPM];
#if defined(SYM_HOST) || defined(SYM_DEVICE)
    if(syncAdvance>=0)advance=syncAdvance;
#endif
    unsigned time=bono_time.phase;
    unsigned straight=bono_bar_fraction(time);
    ride_phase=straight;
    if(ride_kick)ride_kick=ride_kick>(advance>>8)?ride_kick-(advance>>8):0;
    /* Read the outgoing mix before Flow starts a new handoff. The temporary
     * in-block ownership change must not cancel the rest of a sweep. */
    if(deck.active || deck.floor || deck.request || deck.send || deck.armed)
        deck_clock(straight);
    if(bono_time.boundary){
        space_boundary();
        if(bono_time.bar)port_bar();
    }
    if(space.mode)space_shape(straight);
    if(bono_time.boundary){
        /* Snapshot the finished phrase before the score readers clear it. */
        if(flow_change()>=2){
            for(unsigned k=0;k<4;k++){
                unsigned n=0;
                if(ambr.recent_valid[k])for(unsigned i=0;i<16;i++)n+=ambr.recent[k][i]!=0;
                bono_mix.attacks[k]=n;
            }
        }
        if(!amb_pending_ready && !recall_bar){
            if(!travel.paused)bono_mix_boundary(0);
            flow_boundary();
        }else voices.fade=voices.rise=0;
    }
    for(unsigned k=0;k<4;k++){
        struct bono_cursor *c=&bono_cursor[k];
        if(ride[k].kind && (bono_time.boundary || ride[k].slot!=(straight>>12)))ride_clock(k,straight);
        unsigned source=bono_source(k);
        if(source>=BONO_GRID)source=0;
        unsigned style=source && bono_follows(k)?amb_layer_score(k)->policy.active[2]:0;
        unsigned delay=style==AMB_STAGGER?k*3u:0;
        unsigned bar=bono_time.bar;
        if(straight<(delay<<12)){
            if(!bar)source=0;
            else bar--;
        }
        if(source && ((ensemble_stop_mask&(1u<<k)) || ambr.handoff[k] ||
           trk[k].engine!=amb.layer[k].engine || amb.layer[k].base[P_MUTE] ||
           (ambr.solo>=0 && (unsigned)ambr.solo!=k)))source=0;
        if(!source){
            if(c->source){memset(bono_heads[k],0,sizeof bono_heads[k]);bono_release(k);c->source=0;memset(bono_offset[k],0,3);}
            continue;
        }
        unsigned lane=source-1,bank=lane/4,part=lane%4;
        unsigned phase=(straight-(delay<<12))&65535u,swing=amb.layer[k].swing;
        if(swing){
            unsigned pair=phase&8191,split=4096+swing*20;
            unsigned warped=pair<split?pair*4096/split:4096+(pair-split)*4096/(8192-split);
            phase=(phase&~8191u)+warped;
        }
        int shift=bono_score_shift(part,amb_controls.groove_shift[k]);
        if(c->source!=source || c->bar!=bar || c->stagger!=delay || c->score.shift!=shift){
            unsigned picked=bono_phrase_bar(k,source,bar);
            int changed=c->source!=source || c->stagger!=delay || c->score.shift!=shift;
            c->stagger=delay;
            c->kick=!part?bono_kit_pocket(k,source,bar,0):0;
            c->snare=c->kick?bono_kit_pocket(k,source,bar,1):0;
            c->reply=bono_reply_mask(k,source,bar);
            if(c->reply && !bono_reply_pitch(k,source,bar,0))c->reply=0;
#ifdef SYM_DEVICE
            if(duet.seat==k+1)c->reply=0;
#endif
            c->next_reply=changed && phase>1024?(phase+4095)>>12:0;
            if(changed || picked!=c->source_bar+1)bono_release(k);
            else{
                unsigned prev_bank;int prev;
                while((prev=bono_reader_next(&c->score,65535,c->bar,&prev_bank))>=0){
                    unsigned old=bono_gesture(prev).code;
                    if(old<124)bono_note_event(k,old,old,0);
                }
            }
            if(c->source!=source){memset(bono_heads[k],0,sizeof bono_heads[k]);memset(bono_offset[k],0,3);}
            unsigned previous_bank=c->score.bank[0];
            bono_reader_open(&c->score,k,source,bar);
            if(!part && ride[k].kind==R_KIT && !ride_fixed(k))c->score.push=ride[k].v[1];
            unsigned other=shift?bono_donor_bar(k,c->score.bank[0]*4+part+1,bar,shift):picked;
            if(c->score.shift && (other!=c->other_bar+1 || previous_bank!=c->score.bank[0]))bono_release(k);
            c->other_bar=other;c->source=source;c->bar=bar;c->source_bar=picked;
            memset(ambr.recent[k],0,16);
            if(changed && phase>1024)while(bono_reader_next(&c->score,phase-1,bar,&bank)>=0){}
        }
        ambr.recent_valid[k]=ambr.playhead_valid[k]=1;ambr.playhead[k]=phase>>12;
        unsigned reply=c->reply;
        if(c->kick){
            while(c->next_reply<=(phase>>12)){
                unsigned slot=c->next_reply++,step=bar*16+slot;
                if(!((c->kick|c->snare)&(1u<<slot)) || !amb_recall_allows(k,step) ||
                   (style>=AMB_BAR_RELAY && !bono_allow_hit(k,step,style)))continue;
                if(c->kick&(1u<<slot))ride_drum(k,36,slot==0?107:slot&3?82:99);
                if(c->snare&(1u<<slot)){
                    unsigned velocity=(slot&3)?78:99;
#ifdef SYM_DEVICE
                    if(duet.bar.pocket)velocity=66+duet.bar.guide.y*2+(slot==12?4:0);
#endif
                    ride_drum(k,38,velocity);
                }
            }
        }
        if(reply){
            while(c->next_reply<=(phase>>12)){
                unsigned slot=c->next_reply++,step=bar*16+slot;
                if(!(reply&(1u<<slot)) || !amb_recall_allows(k,step) ||
                   (style>=AMB_BAR_RELAY && !bono_allow_hit(k,step,style)))continue;
                unsigned raw=bono_reply_pitch(k,source,bar,slot);
                if(!raw)continue;
                unsigned note=bono_phrase_note(k,raw,bar);
                unsigned velocity=bono_reply_velocity(part,slot);
                unsigned tick=FS*60u/(4u*amb.global[G_BPM]);
                bono_release(k);amb_release(k);
                amb_note(k,note,velocity,tick*(part==1?2:1));
                ambr.recent[k][slot]=raw;ambr.recent_vel[k][slot]=velocity;
            }
        }
        if(phase<c->score.next_phase)continue;
        int event;
        while((event=bono_reader_next(&c->score,phase,bar,&bank))>=0){
            unsigned idx=(unsigned)event,code=bono_gesture(idx).code,v=bono_gesture(idx).value;
            /* Gate attacks only. Note-offs and written send changes always run. */
            if(style>=AMB_BAR_RELAY && (code==124 || code>=128) &&
               !bono_allow_hit(k,bar*16+(bono_phase[idx]>>12),style))continue;
            if(code==124){
                if(amb_recall_allows(k,bar*16+(phase>>12)))
                    bono_slice_start(k,bono_chops[v].start,bono_chops[v].half_steps,
                                     bono_chops[v].pitch,bono_chops[v].gain);
                continue;
            }
            if(code>=125 && code<=127){
                const struct bono_voice *voice=&bono_voices[bank][part];
                unsigned anchor=code==125?voice->echo:code==126?voice->cutoff:voice->room;
                bono_offset[k][code-125]=(int)v-(int)anchor;
                continue;
            }
            int note=code&127;
            if(part){
                int delta=(amb.key+18-bono_keys[bank])%12-6;
                note=clamp(note+delta,1,127);
                if(code>=128)note=bono_phrase_note(k,note,bar);
            }
            if(code>=128){
#ifdef SYM_DEVICE
                if(duet.seat==k+1 &&  amb_walk_value(0) && !(amb_sound_locks()&(1u<<k)))continue;
#endif
                if(reply || bono_replaced_hit(code,v,c->kick,c->snare))continue;
                unsigned slot=bono_phase[idx]>>12;
                if(shift>=16){
                    /* Leave the kick and snare room under the borrowed backing. */
                    if(part==3)v=(v*7+4)/8;
                    if(!part && bono_drum_lane(code&127)==1 && v>=65)v=clamp(v+9,1,127);
                }
                ambr.recent[k][slot]=clamp((int)(code&127)+(part?(int)((amb.key+18-bono_keys[bank])%12)-6:0),1,127);ambr.recent_vel[k][slot]=v;
                if(bar>=bono_lanes[lane].bars && !(amb_sound_locks()&(1u<<k)) && v<90){
                    unsigned h=amb_hash(amb.policy.seed+bar*31u+idx);
                    v=clamp((int)v+((int)(h%31)-15)*amb_controls.motion[k]/100,1,127);
                }
                if(!amb_recall_allows(k,bar*16+(phase>>12)))continue;
            }
            bono_note_event(k,code&127,note,code>=128?v:0);
        }
    }
    bono_time.boundary=0;
    bono_time.phase+=advance;
    if(bono_time.phase>=period){bono_time.phase-=period;bono_time.bar++;bono_time.boundary=1;}
}

/* Add only to rests in a written grid. Downbeats, recorded hits and pitches
 * are anchors. The same ghost/echo rules work with any kit, sub or chord. */
static void bono_grid_step(unsigned k,unsigned step)
{
    amb_layer_t *l=&amb.layer[k];
    unsigned pos=step&15,motion=amb_controls.motion[k];
    uint32_t h=amb_hash(amb.policy.seed+step*131u+k*371u);
    if(!(pos&1) || !motion || (amb_sound_locks()&(1u<<k)))return;
    if(l->role==4){
        unsigned occupied=l->drums[0]|l->drums[1]|l->drums[2]|l->drums[3];
        if(amb_controls.groove_shift[k]<0)return;
        if(occupied && !bono_drum_grid(k,step) && h%220<motion)
            ride_drum(k,(pos&3)==3?38:42,29+(h>>8)%25);
    }else if(l->role!=3 && l->notes[pos] && h%140<motion){
        bono_offset[k][0]=12+(h>>8)%42;
    }else bono_offset[k][0]=0;
}

static int bono_capture(unsigned k)
{
    unsigned source=bono_source(k);
    if(!source)return 0;
    if(source>=BONO_GRID)return 1;
    struct bono_bar_reader r;bono_reader_open(&r,k,source,bono_time.bar);
    r.printed=0;unsigned bank;int i;
    amb_layer_t *l=&amb.layer[k];
    memset(l->notes,0,16);memset(l->drums,0,sizeof l->drums);
    memset(l->velocity,76,16);l->speed=0;
    unsigned reply=bono_reply_mask(k,source,bono_time.bar);
    if(reply && bono_reply_pitch(k,source,bono_time.bar,0)){
        for(unsigned slot=0;slot<16;slot++)if(reply&(1u<<slot)){
            unsigned raw=bono_reply_pitch(k,source,bono_time.bar,slot);
            unsigned dest=bono_grid_slot(amb_controls.groove_shift[k],bono_role_part(l->role),raw,slot+16*bono_time.bar)&15;
            l->notes[dest]=raw;
            l->velocity[dest]=bono_reply_velocity(r.part,slot);
        }
        return 1;
    }
    unsigned kick=!r.part?bono_kit_pocket(k,source,bono_time.bar,0):0;
    unsigned snare=kick?bono_kit_pocket(k,source,bono_time.bar,1):0;
    for(unsigned lane=0;lane<2;lane++){
        unsigned bits=lane?snare:kick;
        for(unsigned slot=0;slot<16;slot++)if(bits&(1u<<slot)){
            unsigned dest=bono_grid_slot(amb_controls.groove_shift[k],0,lane?38:36,bono_time.bar*16+slot)&15;
            l->drums[lane]|=1u<<dest;
        }
    }
    while((i=bono_reader_next(&r,65535,bono_time.bar,&bank))>=0){
        unsigned code=bono_gesture(i).code;
        if(code<128 || bono_replaced_hit(code,bono_gesture(i).value,kick,snare))continue;
        unsigned at=bono_phase[i]>>12,n=code&127;
        unsigned manual_part=bono_role_part(l->role);
        at=bono_grid_slot(amb_controls.groove_shift[k],manual_part,n,bono_time.bar*16+at)&15;
        if(l->role==4){
            unsigned drum=n==36?0:n==38 || n==37?1:n==42 || n==46?2:3;
            l->drums[drum]|=1u<<at;
        }else{
            int delta=r.part?(amb.key+18-bono_keys[bank])%12-6:0;
            l->notes[at]=clamp((int)n+delta,1,127);
        }
        l->velocity[at]=bono_gesture(i).value;
    }
    return 1;
}

static __attribute__((noinline)) void bono_begin_block(unsigned frames)
{
    if(ambr.loading || !song.playing)return;
    if(!ambr.last_play)bono_reset();
    bono_tick(frames);
}

static unsigned bono_grid_bits(unsigned k,unsigned drum_lane)
{
    unsigned source=bono_source(k),bits=0;
    if(!source || source>=BONO_GRID)return 0;
    unsigned reply=bono_reply_mask(k,source,bono_time.bar);
    if(reply && bono_reply_pitch(k,source,bono_time.bar,0))return reply;
    struct bono_bar_reader r;bono_reader_open(&r,k,source,bono_time.bar);
    unsigned kick=!r.part?bono_kit_pocket(k,source,bono_time.bar,0):0;
    unsigned snare=kick?bono_kit_pocket(k,source,bono_time.bar,1):0;
    bits=drum_lane==0?kick:drum_lane==1?snare:0;
    r.printed=0;unsigned bank;int i;
    while((i=bono_reader_next(&r,65535,bono_time.bar,&bank))>=0){
        unsigned code=bono_gesture(i).code,n=code&127;
        if(code<128 || bono_replaced_hit(code,bono_gesture(i).value,kick,snare))continue;
        unsigned drum=n==36?0:n==38 || n==37?1:n==42 || n==46?2:3;
        if(amb.layer[k].role!=4 || drum_lane==drum)bits|=1u<<(bono_phase[i]>>12);
    }
    return bits;
}
