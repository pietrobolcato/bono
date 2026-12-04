/* SPDX-License-Identifier: GPL-3.0-only */
/* Each layer chooses its own phrase bank. No dispatch on the current preset. */
#include "bono_scores.h"
static struct bono_cursor {
    uint32_t bar;
    uint16_t next,end;
    uint8_t source,source_bar,stagger,keys[8],original[8],count;
} bono_cursor[4];
static struct {uint32_t phase,bar;} bono_time;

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
    memset(bono_offset,0,sizeof bono_offset);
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
/* Complement gives a free part priority even when it sits on a later layer.
 * Look ahead within its chosen bar so an early or swung snare still owns its
 * sixteenth. A score bar is immutable, so scanning it once is enough. */
static unsigned bono_score_hits(unsigned k,unsigned source,unsigned bar)
{
    static struct {uint16_t tag,notes,slices;} cache[4];
    unsigned lane=source-1, index=bono_lanes[lane].offset+bono_phrase_bar(k,source,bar);
    if(cache[k].tag!=index+1){
        unsigned notes=0,slices=0;
        for(unsigned i=bono_bar_index[index];i<bono_bar_index[index+1];i++){
            unsigned code=bono_events[i].code,bit=1u<<(bono_events[i].phase>>12);
            if(code>=128)notes|=bit;
            else if(code==124)slices|=bit;
        }
        cache[k].notes=notes;cache[k].slices=slices;cache[k].tag=index+1;
    }
    return bono_lanes[lane].sliced && amb.layer[k].role==4 && !amb.layer[k].patch
        ?cache[k].slices:cache[k].notes;
}
static int bono_anchor_hit(unsigned k,unsigned source,unsigned step)
{
    const amb_layer_t *l=&amb.layer[k];
    if(source && source!=BONO_GRID)return (bono_score_hits(k,source,step/16)>>(step&15))&1u;
    if(!l->generated || source==BONO_GRID){
        if(l->role==4)return ((l->drums[0]|l->drums[1]|l->drums[2]|l->drums[3])>>(step&15))&1u;
        unsigned speed=amb_routed(k,ROUTE_SPEED,l->speed,0,3);
        return !(step% (1u<<speed)) && l->notes[(step>>speed)&15];
    }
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
        if(c->source!=source || c->bar!=bar || c->stagger!=delay){
            unsigned picked=bono_phrase_bar(k,source,bar);
            int changed=c->source!=source || c->stagger!=delay;
            c->stagger=delay;
            if(changed || picked!=c->source_bar+1)bono_release(k);
            else while(c->next<c->end){ /* very late gates at a changed tempo */
                unsigned old=bono_events[c->next++].code;
                if(old<124)bono_note_event(k,old,old,0);
            }
            if(changed)memset(bono_heads[k],0,sizeof bono_heads[k]);
            if(changed)memset(bono_offset[k],0,3);
            unsigned index=bono_lanes[lane].offset+picked;
            c->next=bono_bar_index[index];c->end=bono_bar_index[index+1];
            c->source=source;c->bar=bar;c->source_bar=picked;
            memset(ambr.recent[k],0,16);
            if(changed && phase>1024)
                while(c->next<c->end && bono_events[c->next].phase<phase)c->next++;
        }
        ambr.recent_valid[k]=ambr.playhead_valid[k]=1;ambr.playhead[k]=phase>>12;
        while(c->next<c->end && bono_events[c->next].phase<=phase){
            unsigned idx=c->next++,code=bono_events[idx].code,v=bono_events[idx].value;
            int printed=amb.layer[k].role==4 && amb.layer[k].patch==0;
            /* Gate attacks only. Note-offs and written send changes always run. */
            if(style>=AMB_BAR_RELAY && (code==124 || code>=128) &&
               !bono_allow_hit(k,bar*16+(bono_events[idx].phase>>12),style))continue;
            if(code==124){
                if(printed && amb_recall_allows(k,bar*16+(phase>>12)))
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
                ambr.recent[k][slot]=note;ambr.recent_vel[k][slot]=v;
                if(bar>=bono_lanes[lane].bars && !(amb_sound_locks()&(1u<<k)) && v<90){
                    unsigned h=amb_hash(amb.policy.seed+bar*31u+idx);
                    v=clamp((int)v+((int)(h%31)-15)*amb_controls.motion[k]/100,1,127);
                }
                if(!amb_recall_allows(k,bar*16+(phase>>12)))continue;
            }
            if(!(printed && bono_lanes[lane].sliced))bono_note_event(k,code&127,note,code>=128?v:0);
        }
    }
    bono_time.phase+=advance;
    if(bono_time.phase>=period){bono_time.phase-=period;bono_time.bar++;}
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
        if(occupied && !(occupied&(1u<<pos)) && h%220<motion)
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
    unsigned lane=source-1;
    unsigned index=bono_lanes[lane].offset+bono_phrase_bar(k,source,bono_time.bar);
    amb_layer_t *l=&amb.layer[k];
    memset(l->notes,0,16);memset(l->drums,0,sizeof l->drums);
    memset(l->velocity,76,16);l->speed=0;
    for(unsigned i=bono_bar_index[index];i<bono_bar_index[index+1];i++){
        unsigned code=bono_events[i].code;
        if(code<128)continue;
        unsigned at=bono_events[i].phase>>12,n=code&127;
        if(l->role==4){
            unsigned drum=n==36?0:n==38 || n==37?1:n==42 || n==46?2:3;
            l->drums[drum]|=1u<<at;
        }else{
            int delta=lane%4?(amb.key+18-bono_keys[lane/4])%12-6:0;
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
    unsigned lane=source-1,index=bono_lanes[lane].offset+bono_phrase_bar(k,source,bono_time.bar);
    for(unsigned i=bono_bar_index[index];i<bono_bar_index[index+1];i++){
        unsigned code=bono_events[i].code,n=code&127;
        if(code<128)continue;
        unsigned drum=n==36?0:n==38 || n==37?1:n==42 || n==46?2:3;
        if(amb.layer[k].role!=4 || drum_lane==drum)bits|=1u<<(bono_events[i].phase>>12);
    }
    return bits;
}
