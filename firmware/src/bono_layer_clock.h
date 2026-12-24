/* SPDX-License-Identifier: GPL-3.0-only */
/* There is no second sequencer. Read ownership and empty slots from the
 * same score as Follow. Only the last answer or a fill uses a new gate. */
static int ride_allowed(unsigned k,unsigned step)
{
    if((ensemble_stop_mask&(1u<<k)) || ambr.handoff[k] || !amb.layer[k].level ||
       amb.layer[k].base[P_MUTE] || (ambr.solo>=0 && ambr.solo!=(int)k) ||
       !amb_keep_onset(k,step) || !amb_recall_allows(k,step) || trk[k].engine!=amb.layer[k].engine)return 0;
    unsigned style=amb_layer_score(k)->policy.active[2];
    return !bono_follows(k) || style<AMB_BAR_RELAY || bono_allow_hit(k,step,style);
}
static __attribute__((noinline)) void ride_clock(unsigned k,unsigned phase)
{
    ride_t *r=ride+k;
    unsigned slot=phase>>12;
    r->slot=slot;
    unsigned g=bono_source(k),p=r->kind;
    if(p!=ride_kind(k)){memset(r,0,sizeof *r);return;}
    if(!bono_time.boundary && !r->shot && !r->extras)return;
    int fixed=ride_fixed(k);
    if(bono_time.boundary){
        r->shot=fixed && p!=R_BED && p!=R_CUT?0:r->next;r->next=0;
        r->heard=r->pitch=r->hits=r->extras=0;
        if((p==R_KIT || p==R_REPLY || p==R_SUB) && !fixed &&
           (r->shot || (p==R_KIT && r->v[0]>0))){
            if(g && g!=BONO_GRID)r->hits=bono_score_hits(k,g,bono_time.bar);
            else for(unsigned j=0;j<16;j++)
                if(bono_anchor_hit(k,g,bono_time.bar*16+j))r->hits|=1u<<j;
            if(p==R_KIT && r->v[0]>0){
                /* Odd, quiet spaces first. Never displace a written attack. */
                static const uint8_t gaps[]={4,9,1,15,7,11,5,13,3,6,10,14};
                int n=r->v[0];
                for(unsigned j=0;j<NELEM(gaps)&&n;j++){
                    unsigned bit=1u<<gaps[j];
                    if(!(bit&r->hits)){r->extras|=bit;n--;}
                }
            }
        }
    }
    if(fixed || !r->heard || (p!=R_KIT && p!=R_REPLY) ||
       (!r->shot && !r->extras) || !ride_allowed(k,bono_time.bar*16+slot))return;
    if(p==R_KIT){
        if(deck.fill || (bono_cursor[k].score.printed && g && g!=BONO_GRID &&
            bono_lanes[(g-1)/4*4].sliced))return;
        if(r->shot && slot>=12){
            if(r->shot>0 && (slot==12 || slot==15) && !(r->hits&(1u<<slot)))
                trk_note_on(&trk[k],slot==12?45:50,slot==12?83:102);
        }else if(r->v[0]>0 && (r->extras&(1u<<slot)))
            trk_note_on(&trk[k],slot==9?37:42,slot==1?48:56);
    }else if(slot==15 && !(r->hits&0x8000) && !bono_cursor[k].count && !ambr.held_n[k]){
        amb_note(k,clamp(r->pitch+r->shot*12,1,127),86,FS*11/amb.global[G_BPM]);
    }
}
/* Called only for sequenced attacks. Keyboard and MIDI notes keep their
 * own velocities. Remember the transposed note for its original note-off. */
static __attribute__((noinline)) unsigned ride_hit(unsigned k,unsigned *key,unsigned vel)
{
    ride_t *r=ride+k;
    int a=r->v[0],note=*key;
    unsigned slot=ride_phase>>12;
    if(r->kind==R_KIT){
        if(note!=36 && note!=35){
            if(ride_fixed(k))vel=clamp((int)vel*(100+a*15)/100,1,127);
            else{
                if(r->shot<0 && slot>=12 && !deck.fill)return 0;
                unsigned lane=bono_drum_lane(note);
                int rank=lane==2?(vel<55?1:vel<80?2:3):lane==3?4:vel<62?2:5;
                if(rank<=-a)return 0;
            }
        }
    }else if(r->kind==R_REPLY){
        int x=r->heard && r->heard!=slot+1?-a:a;
        vel=clamp((int)vel*(100+20*x)/100,1,127);
        r->pitch=note;
    }else if(r->kind==R_SUB && r->shot && !ride_fixed(k) &&
             (r->hits?!(r->hits>>(slot+1)):slot>=12)){
        if(!r->hits && r->pitch)return vel;
        r->pitch=1;
        if(r->shot<0)return 0;
        *key=clamp(note+12,1,127);
    }
    if(!r->heard)r->heard=slot+1;
    return vel;
}
static void ride_drum(unsigned k,unsigned key,unsigned vel)
{
    if(ride[k].kind)vel=ride_hit(k,&key,vel);
    if(vel)trk_note_on(&trk[k],key,vel);
}
