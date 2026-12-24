/* SPDX-License-Identifier: GPL-3.0-only */
/* Classify the job, not the preset or slot. Keep the travelling part's
 * assignment when a visiting sound temporarily replaces the instrument. */
static int ride_sliced(unsigned k);
static unsigned ride_kind(unsigned k)
{
    const amb_layer_t *l=bono_starting_voice(k);
    if(l->role==6 || l->engine==ENGI_VOICE || amb_acid(l))return 0;
    if(l->role==4)return ride_sliced(k)?R_CUT:R_KIT;
    if(l->role==3)return R_SUB;
    return l->role==1 || l->role==5 || bono_part(k)==3?R_BED:R_REPLY;
}
static int ride_fixed(unsigned k)
{
    unsigned g=amb_controls.groove[k];
    return !amb.layer[k].generated || amb.layer[k].mode==AMB_ARP ||
        (amb_sound_locks()&(1u<<k)) || (g && !amb_controls.motion[k]) ||
        (g==BONO_GRID && (amb_controls.walk[5]&4));
}
static int ride_hold(unsigned k,unsigned kind,unsigned i)
{
    if(kind==R_KIT && i==1 && (!amb_controls.groove[k] || amb_controls.groove[k]==BONO_GRID))return 1;
    return (kind==R_KIT?(i&1):kind==R_SUB?i!=1:kind==R_REPLY && i==3) && ride_fixed(k);
}
static const char *const ride_labels[][4]={
    {"INTENSITY","PUSH","HATS","FILL"},
    {"LENGTH","DUCK","GLIDE","LIFT"},
    {"FOCUS","RING","SEND","ANSWER"},
    {"RISE","SHADE","DRIFT","SWELL"},
    {"WEIGHT","SEND","ROOM","SWELL"}
};
static const char *const ride_once[][2]={
    {"Strip","Toms"},{"Rest","Up 8ve"},{"Low","High"},{"Dip","Bloom"},{"Dip","Bloom"}
};
static void ride_turn(unsigned k,unsigned p,unsigned i,int d)
{
    ride_t *r=ride+k;
    ambr.last_edit_route[k]=0;
    if(i==3 && !song.playing){amb_say("PRESS PLAY FIRST");return;}
    if(ride_hold(k,p,i)){amb_say("NOTES HELD");return;}
    if(r->kind!=p){memset(r,0,sizeof *r);r->kind=p;}
    if(i<3)r->v[i]=clamp(r->v[i]+d,p==R_SUB && i==1?0:-4,4);
    else if(!r->shot && !r->next)r->next=d<0?-1:1;
    ambr.dirty=1;
}
static int ride_hats(unsigned k)
{
    return k<4 && ride[k].kind==R_KIT?ride[k].v[2]*15:0;
}
/* All offsets ride the already modulated controls. Never feed a previous
 * offset back into the next control block. No per-sample work here. */
static __attribute__((noinline)) void ride_mix(unsigned k,track_t *t)
{
    ride_t *r=ride+k;
    unsigned p=r->kind;
    /* Source and role changes reset immediately. The clock rechecks the
     * job once per step, outside the mixer hot path. */
    int a=r->v[0],b=r->v[1],c=r->v[2],shot=r->shot;
    int16_t *v=t->p;
    r->depth=r->tint=0;
    if(!(a || b || c || shot)){
        if(!r->next){r->extras=0;r->heard=0;r->kind=0;}
        return;
    }
    if(p==R_SUB){
        if(!ride_fixed(k)){
            r->depth=c;
            v[P_GLIDE]=clamp(c<0?24-c*7:v[P_GLIDE]+c*22,0,127);
            v[P_REL]=clamp(v[P_REL]+a*13,0,127);
            if(a<0){
                v[P_DEC]=clamp(v[P_DEC]+a*4,1,127);
                v[P_SUS]=v[P_SUS]*(6+a)/6;
            }
        }
        if(b && ride_kick){
            int reduction=(int)(ride_kick*b*26>>12);
            v[P_LEVEL]=v[P_LEVEL]*(128-reduction)>>7;
        }
    }else if(p==R_REPLY){
        v[P_REL]=clamp(v[P_REL]+b*15,0,127);
        if(b<0)v[P_DEC]=clamp(v[P_DEC]+b*10,1,127);
        v[P_DLY]=clamp(v[P_DLY]+c*29,0,127);
    }else if(p==R_BED || p==R_CUT){
        int x=ride_phase>>8,arc=x<128?x:255-x;
        int gain=128;
        if(p==R_CUT){
            /* A printed break is one stereo instrument. Leave its slices intact. */
            gain+=a*14;
            v[P_DLY]=clamp(v[P_DLY]+b*26,0,127);
            v[P_REV]=clamp(v[P_REV]+c*22,0,127);
        }else{
            /* Drift sweeps through centre twice a bar. Tilt the spectrum as
             * well as the pan, so the gesture survives a mono speaker. */
            int wave=x<64?x:x<192?128-x:x-256;
            int drift=wave*c/5;
            int colour=b*11+drift;
            int attack=v[P_ATK];
            if(a<0)v[P_ATK]=attack*(4+a)/4;
            if(a>0 && attack<98)v[P_ATK]=attack+(98-attack)*a/4;
            if(a>0)gain+=a*4;
            v[P_PAN]=clamp(v[P_PAN]+drift,-64,63);
            v[P_FCUT]=clamp(v[P_FCUT]+colour,0,127);
            /* The analogue oscillator has a dedicated tone control.
             * Avoid running a second crossover on the same harmonics. */
            if(!t->engine){
                v[P_E4]=clamp(v[P_E4]+colour,0,127);
                gain+=clamp(colour/3,-12,20);
            }else r->tint=clamp(colour,-56,44);
        }
        if(shot){
            /* Meet the unmodified level at both bar edges. Bloom draws
             * back first, then crests on beat four with a longer tail. */
            int move=shot<0?-arc*7/8:x<64?-x:x<192?x-128:(255-x);
            gain+=move;
            v[P_REV]=clamp(v[P_REV]+(shot>0?arc/2:-arc/3),0,127);
        }
        v[P_LEVEL]=clamp(v[P_LEVEL]*gain>>7,0,127);
    }
}

/* A single gentle shelf for non-analogue beds. Slew the amount so the
 * effect can disappear at centre without a discontinuity. Keep the user's
 * EQ and its isolator independent, even at the ends of the sweep. */
static __attribute__((noinline)) void ride_shade(ride_t *r,int32_t *b,unsigned n)
{
    int amount=r->shelf+clamp(r->tint-r->shelf,-2,2);
    int32_t low=r->pole;
    for(unsigned i=0;i<n;i++){
        low+=(b[i]-low)>>4;
        b[i]+=((b[i]-low)*amount)>>6;
    }
    r->shelf=amount;
    r->pole=amount?low:0;
}
