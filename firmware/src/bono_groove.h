/* SPDX-License-Identifier: GPL-3.0-only */
/* Each layer chooses its own phrase bank. No dispatch on the current preset. */
#include "bono_scores.h"
/* Merge attacks from two neighbouring phrase banks, retaining the timing and
 * automation of the home part. Indices address immutable flash data. */
struct bono_bar_reader {
    unsigned next_phase;
    uint16_t next[3],end[3];
    uint8_t bank[3],part,split,printed;
    int8_t shift;
};
static struct bono_cursor {
    uint32_t bar;
    struct bono_bar_reader score;
    uint8_t source,source_bar,other_bar,stagger,keys[8],original[8],count;
} bono_cursor[4];
static struct {uint32_t phase,bar;uint8_t boundary;} bono_time;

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
static void bono_reset(void)
{
    for(unsigned k=0;k<4;k++)bono_release(k);
    memset(bono_heads,0,sizeof bono_heads);
    memset(bono_cursor,0,sizeof bono_cursor);memset(&bono_time,0,sizeof bono_time);
    bono_time.boundary=1;memset(bono_offset,0,sizeof bono_offset);
}
/* The opening uses the authored arrangement, including its breakdown. In a
 * continuing session, choose complete interior four-bar phrases together.
 * A layer with zero motion repeats its full authored arrangement. */
static unsigned bono_phrase_bar(unsigned k,unsigned source,uint32_t bar)
{
    unsigned bars=bono_lanes[source-1].bars,motion=amb_controls.motion[k];
    if(bono_section(k)==1)return 4+(bar%4);
    if(bono_section(k)==2)return 16+(bar%4);
    if((bar<bars && motion==45) || !motion || (amb_sound_locks()&(1u<<k)))return bar%bars;
    unsigned elapsed=bar>=bars?bar-bars:bar,group=elapsed/4;
    unsigned hash=amb_hash(amb.policy.seed+group*311u);
    unsigned phrase=group%3;
    if((hash>>16)%100<motion)phrase=hash%3;
    return 4+4*phrase+(elapsed&3);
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
    unsigned beat_bar=bar&3;
    if(part==2)return (home+(beat_bar<2?reply:offset))&3;
    if(part!=3 && beat_bar==3)return (home+reply)&3;
    return (home+offset)&3;
}
static unsigned bono_donor_bar(unsigned k,unsigned source,unsigned bar,int shift)
{
    unsigned written=bono_phrase_bar(k,source,bar);
    if(shift<16 || bono_section(k))return written;
    /* Borrow interior bars while keeping their order within each phrase. */
    return written<4?4+written:4+(written-4)%12;
}
static void bono_reader_open(struct bono_bar_reader *r,unsigned k,unsigned source,unsigned bar)
{
    unsigned part=(source-1)%4,home=(source-1)/4;
    int shift=bono_score_shift(part,amb_controls.groove_shift[k]);
    unsigned offset=shift>0?(unsigned)shift/4:0;
    r->bank[0]=(home+offset)%4;r->bank[1]=(r->bank[0]+1)%4;r->bank[2]=home;
    r->split=shift>0?(unsigned)shift%4:0;r->shift=shift;r->part=part;
    if(shift>=16){
        r->bank[0]=bono_section_bank(home,part,(unsigned)shift/16,bar);
        r->bank[1]=bono_section_bank(home,part,(unsigned)shift/16,(bar&~3u)+((bar&3)==3?0:3));
        r->split=part==0?1+((bar>>1)&1):0; /* hats throughout, then the answering snare */
    }
    r->next_phase=0;
    r->printed=bono_printed_bar(k,bar);
    for(unsigned i=0;i<3;i++){
        if((i==1 && !r->split) || (i==2 && r->bank[0]==home)){r->next[i]=r->end[i]=0;continue;}
        unsigned lane=4*r->bank[i]+part;
        unsigned picked=i==2?bono_phrase_bar(k,lane+1,bar):bono_donor_bar(k,lane+1,bar,shift);
        unsigned index=bono_lanes[lane].offset+picked;
        r->next[i]=bono_bar_index[index];r->end[i]=bono_bar_index[index+1];
    }
}
/* Offer the choice on a recorded drum part and when Travel borrows one. */
static int bono_can_fill(unsigned k,unsigned patch)
{
    unsigned source=bono_source(k);
    if(!patch || amb.layer[k].role!=4 || !source || source==BONO_GRID || (source-1)%4)return 0;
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
/* Return the next audible or automation event at/before phase, or -1. */
static int bono_reader_next(struct bono_bar_reader *r,unsigned phase,unsigned bar,unsigned *bank)
{
    if(!r->split && r->bank[0]==r->bank[2] && r->shift>=0){
        while(r->next[0]<r->end[0] && bono_events[r->next[0]].phase<=phase){
            unsigned idx=r->next[0]++,code=bono_events[idx].code;*bank=r->bank[0];
            if((code>=125 && code<=127) || ((code==124)==(r->printed && bono_lanes[*bank*4+r->part].sliced)))return idx;
        }
        return -1;
    }
    /* Most control ticks fall between attacks. Keep the earliest pending
     * phase so three flash streams need only be scanned when one is due. */
    if(phase<r->next_phase)return -1;
    for(;;){
        unsigned stream=0,limit=65536;
        for(unsigned i=0;i<3;i++)if(r->next[i]<r->end[i]){
            unsigned at=bono_events[r->next[i]].phase;
            if(at<limit){stream=i;limit=at;}
        }
        r->next_phase=limit;
        if(limit>phase)return -1;
        unsigned idx=r->next[stream]++,code=bono_events[idx].code;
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
static unsigned bono_score_hits(unsigned k,unsigned source,unsigned bar)
{
    static struct bono_hit_cache {uint32_t bar;uint16_t bits;uint8_t source,printed,section,motion,locked;int8_t shift;uint32_t seed;} cache[4];
    unsigned printed=bono_printed_bar(k,bar),locked=!!(amb_sound_locks()&(1u<<k));
    if(cache[k].source!=source || cache[k].bar!=bar || cache[k].printed!=printed ||
       cache[k].shift!=amb_controls.groove_shift[k] || cache[k].seed!=amb.policy.seed ||
       cache[k].motion!=amb_controls.motion[k] || cache[k].locked!=locked || cache[k].section!=bono_section(k)){
        struct bono_bar_reader r;bono_reader_open(&r,k,source,bar);
        unsigned bank,bits=0;int idx;
        while((idx=bono_reader_next(&r,65535,bar,&bank))>=0){
            unsigned code=bono_events[idx].code;
            if(code>=128 || code==124)bits|=1u<<(bono_events[idx].phase>>12);
        }
        cache[k]=(struct bono_hit_cache){bar,bits,source,printed,bono_section(k),amb_controls.motion[k],locked,amb_controls.groove_shift[k],amb.policy.seed};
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
    if(i==c->count){
        if(i==NELEM(c->keys)){trk_note_off(&trk[k],c->keys[0]);i=0;}
        else c->count++;
        c->keys[i]=(uint8_t)note;c->original[i]=(uint8_t)original;
    }
    if(c->keys[i]!=note){trk_note_off(&trk[k],c->keys[i]);c->keys[i]=(uint8_t)note;}
    trk_note_on(&trk[k],note,velocity);
}
static void bono_tick(unsigned frames)
{
    const unsigned period=FS*240u;
    unsigned advance=frames*(unsigned)amb.global[G_BPM];
    if(bono_time.boundary){
        bono_time.boundary=0;
        if(!amb_pending_ready && !travel.paused)bono_mix_boundary(0);
    }
    unsigned time=bono_time.phase;
    unsigned straight=(unsigned)(((uint64_t)time<<16)/period);
    for(unsigned k=0;k<4;k++){
        struct bono_cursor *c=&bono_cursor[k];
        unsigned source=bono_source(k);
        if(source==BONO_GRID)source=0;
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
            if(changed || picked!=c->source_bar+1)bono_release(k);
            else{
                unsigned prev_bank;int prev;
                while((prev=bono_reader_next(&c->score,65535,c->bar,&prev_bank))>=0){
                    unsigned old=bono_events[prev].code;
                    if(old<124)bono_note_event(k,old,old,0);
                }
            }
            if(c->source!=source){memset(bono_heads[k],0,sizeof bono_heads[k]);memset(bono_offset[k],0,3);}
            unsigned previous_bank=c->score.bank[0];
            bono_reader_open(&c->score,k,source,bar);
            unsigned other=bono_donor_bar(k,c->score.bank[0]*4+part+1,bar,shift);
            if(c->score.shift && (other!=c->other_bar+1 || previous_bank!=c->score.bank[0]))bono_release(k);
            c->other_bar=other;c->source=source;c->bar=bar;c->source_bar=picked;
            memset(ambr.recent[k],0,16);
            if(changed && phase>1024)while(bono_reader_next(&c->score,phase-1,bar,&bank)>=0){}
        }
        ambr.recent_valid[k]=ambr.playhead_valid[k]=1;ambr.playhead[k]=phase>>12;
        int event;
        while((event=bono_reader_next(&c->score,phase,bar,&bank))>=0){
            unsigned idx=(unsigned)event,code=bono_events[idx].code,v=bono_events[idx].value;
            /* Gate attacks only. Note-offs and written send changes always run. */
            if(style>=AMB_BAR_RELAY && (code==124 || code>=128) &&
               !bono_allow_hit(k,bar*16+(bono_events[idx].phase>>12),style))continue;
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
            }
            if(code>=128){
                unsigned slot=bono_events[idx].phase>>12;
                if(shift>=16){
                    /* Leave the kick and snare room under the borrowed backing. */
                    if(part==1 || part==3)v=(v*7+4)/8;
                    if(!part && bono_drum_lane(code&127)==1 && v>=65)v=clamp(v+9,1,127);
                }
                ambr.recent[k][slot]=note;ambr.recent_vel[k][slot]=v;
                if(bar>=bono_lanes[lane].bars && !(amb_sound_locks()&(1u<<k)) && v<90){
                    unsigned h=amb_hash(amb.policy.seed+bar*31u+idx);
                    v=clamp((int)v+((int)(h%31)-15)*amb_controls.motion[k]/100,1,127);
                }
                if(!amb_recall_allows(k,bar*16+(phase>>12)))continue;
            }
            bono_note_event(k,code&127,note,code>=128?v:0);
        }
    }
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
            trk_note_on(&trk[k],(pos&3)==3?38:42,29+(h>>8)%25);
    }else if(l->role!=3 && l->notes[pos] && h%140<motion){
        bono_offset[k][0]=12+(h>>8)%42;
    }else bono_offset[k][0]=0;
}

static int bono_capture(unsigned k)
{
    unsigned source=bono_source(k);
    if(!source)return 0;
    if(source==BONO_GRID)return 1;
    struct bono_bar_reader r;bono_reader_open(&r,k,source,bono_time.bar);
    r.printed=0;unsigned bank;int i;
    amb_layer_t *l=&amb.layer[k];
    memset(l->notes,0,16);memset(l->drums,0,sizeof l->drums);
    memset(l->velocity,76,16);l->speed=0;
    while((i=bono_reader_next(&r,65535,bono_time.bar,&bank))>=0){
        unsigned code=bono_events[i].code;
        if(code<128)continue;
        unsigned at=bono_events[i].phase>>12,n=code&127;
        unsigned manual_part=bono_role_part(l->role);
        at=bono_grid_slot(amb_controls.groove_shift[k],manual_part,n,at)&15;
        if(l->role==4){
            unsigned drum=n==36?0:n==38 || n==37?1:n==42 || n==46?2:3;
            l->drums[drum]|=1u<<at;
        }else{
            int delta=r.part?(amb.key+18-bono_keys[bank])%12-6:0;
            l->notes[at]=clamp((int)n+delta,1,127);
        }
        l->velocity[at]=bono_events[i].value;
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
    if(!source || source==BONO_GRID)return 0;
    struct bono_bar_reader r;bono_reader_open(&r,k,source,bono_time.bar);
    r.printed=0;unsigned bank;int i;
    while((i=bono_reader_next(&r,65535,bono_time.bar,&bank))>=0){
        unsigned code=bono_events[i].code,n=code&127;
        if(code<128)continue;
        unsigned drum=n==36?0:n==38 || n==37?1:n==42 || n==46?2:3;
        if(amb.layer[k].role!=4 || drum_lane==drum)bits|=1u<<(bono_events[i].phase>>12);
    }
    return bits;
}
