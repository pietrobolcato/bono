/* SPDX-License-Identifier: GPL-3.0-only */
/* Phrase is the seed. Live and queued bars are transient and never borrow
 * the user's manual grid or advance another layer's random stream. */
typedef struct { uint8_t phrase,density,accent,slide; } acid_line_t;
typedef struct { uint8_t note,velocity,slide; } acid_hit_t;
static struct {
    acid_line_t live,next;
    uint16_t heard;
} acid_part[4];
static unsigned acid_confirm,acid_confirm_at;
static const acid_line_t acid_open={2,8,24,0};
static int acid_active(unsigned k)
{
    const amb_layer_t *l=amb.layer+k;
    return amb_controls.groove[k]>=BONO_ACID && l->generated && l->mode!=AMB_ARP && amb_mono_role(l);
}
/* Schema 16 fits a full mic take with exactly eight bytes left in schema
 * 15. The upper five section bits were zero. Keep section and Follow in
 * their original low three bits. A zero phrase means never edited. */
static acid_line_t acid_read(const amb_song_controls_t *c,unsigned k)
{
    unsigned v=c->acid[k],s=c->section[k];
    return (acid_line_t){(s>>3)&7,1+(s>>6)+((v>>14)<<2),v&127,(v>>7)&127};
}
static void acid_store(amb_song_controls_t *c,unsigned k,acid_line_t p)
{
    unsigned n=p.density-1;
    c->section[k]=(c->section[k]&7)|(p.phrase<<3)|((n&3)<<6);
    c->acid[k]=p.accent|(p.slide<<7)|((n>>2)<<14);
}
static void acid_clear(unsigned k)
{
    memset(&acid_part[k],0,sizeof acid_part[k]);
    if(acid_confirm==k+1)acid_confirm=0;
}
/* The written opening uses the same editable four controls as live Acid.
 * A player edit takes ownership at the next boundary, even during a rest. */
static acid_line_t silver_bar(unsigned bar)
{
    static const acid_line_t shape[]={
        {3,2,12,0},{3,5,24,54},{3,7,59,82},{7,8,28,76},
        {3,10,53,79},{4,9,46,82},{7,12,68,83},{5,6,44,69},
        {3,14,66,66},{7,15,69,81},{1,4,28,49},{3,0,0,0}
    };
    static const uint8_t score[]={
        0,0,11,1,0,0,10,1,1,1,1,2,1,1,1,2,
        2,2,2,3,2,2,2,3,4,4,2,3,4,4,4,5,
        4,4,4,5,6,4,4,5,6,4,3,5,10,7,7,10,
        11,11,11,10,11,11,10,0,1,0,7,3,1,2,3,11,
        8,8,8,9,8,8,8,9,9,8,9,6,9,8,8,5,
        4,5,2,3,4,1,1,2,1,1,7,10,2,2,2,3,
    };
    return shape[score[bar%NELEM(score)]];
}
/* Moon lets the pad finish a phrase before answering. Each entry
 * gives four bars of density, including complete rests at the crest. */
static acid_line_t acid_score(unsigned source,unsigned bar)
{
    if(source==BONO_SILVER)return silver_bar(bar);
    static const uint8_t notes[]={6,6,0,4,7,6,0,0,8,6,4,0,0,3,0,0,0,6,8,6,0,5,4,0};
    return (acid_line_t){5,notes[bar%96/4],47,76};
}
static acid_line_t acid_current(unsigned k)
{
    acid_line_t p=acid_part[k].live;
    if(p.phrase)return p;
    if(amb_controls.groove[k]>=BONO_SILVER)return acid_score(amb_controls.groove[k],0);
    return acid_read(&amb_controls,k);
}
static void acid_boundary(unsigned k)
{
    acid_part[k].heard=0;
    if(acid_part[k].next.phrase){
        amb_controls.groove[k]=BONO_ACID;
        acid_store(&amb_controls,k,acid_part[k].next);
        acid_part[k].next.phrase=acid_part[k].live.phrase=0;
    }
}
static unsigned acid_rank(unsigned slot)
{
    static const uint8_t order[]={0,9,5,2,10,7,14,4,6,15,1,11,3,13,8,12};
    return order[slot&15];
}
static unsigned amb_pool_nearest(unsigned note);
static acid_hit_t acid_hit(acid_line_t p,unsigned slot)
{
    static const uint8_t steps[]={0,3,5,7,10,12,15};
    if(acid_rank(slot)>=p.density)return (acid_hit_t){0};
    unsigned ix=slot%8?(slot*5+(slot%3+1)*p.phrase+slot/5)%7:0;
    unsigned prev=(slot+15)&15;
    /* Bass patches already carry their own register in P_TRANS. */
    return (acid_hit_t){amb_pool_nearest(48+amb.key+steps[ix]),
        (slot*61+8)%100<p.accent?112:67,
        acid_rank(prev)<p.density && (prev*39+18)%100<p.slide};
}
static void acid_turn(unsigned k,unsigned n,int delta)
{
    ambr.loading=1;acid_confirm=0;ambr.last_edit_route[k]=0;
    acid_line_t from=acid_current(k),p=acid_part[k].next;
    if(!p.phrase)p=from;
    if(!n)p.phrase=clamp(p.phrase+delta,1,7);
    if(n==1)p.density=clamp(p.density+delta,1,16);
    if(n==2)p.accent=clamp(p.accent+delta,0,100);
    if(n==3)p.slide=clamp(p.slide+delta,0,100);
    if(!p.density)p.density=1;
    acid_part[k].next=p;
    if(!memcmp(&p,&from,sizeof p))acid_part[k].next.phrase=0;
    if(!song.playing)acid_boundary(k);
    ambr.loading=0;ambr.dirty=1;
}
static int acid_overwrite(unsigned k)
{
    return acid_confirm==k+1 && fm1_ms-acid_confirm_at<4000;
}
static acid_line_t acid_shown(unsigned k)
{
    return acid_part[k].next.phrase?acid_part[k].next:acid_current(k);
}
