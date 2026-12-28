/* SPDX-License-Identifier: GPL-3.0-only
 * A film address belongs to the musical point, independent of the active
 * screen. A return copies the source verbatim, even across districts. */
enum { PORT_CITY, PORT_BRIDGE, PORT_SEA, PORT_VAULT };
typedef struct {
    uint32_t key;
    uint8_t kind,from,cam,fast:1,mood:2;
} port_site_t;
static volatile uint8_t port_light[4];
static struct {
    port_site_t site;
    uint8_t bar,cam;
} port_run;
static port_site_t port_plan(port_site_t last,unsigned key,int energy,int written)
{
    unsigned zone;
    switch(last.kind){
    case PORT_SEA:zone=PORT_BRIDGE;break;
    case PORT_BRIDGE:zone=last.from==PORT_SEA?(energy>3?PORT_VAULT:PORT_CITY):
        last.from==PORT_VAULT || energy<2 || key&1?PORT_SEA:PORT_VAULT;break;
    case PORT_VAULT:zone=last.from==PORT_BRIDGE?PORT_CITY:PORT_BRIDGE;break;
    default:zone=last.from==PORT_VAULT || energy<3 || key&2?PORT_BRIDGE:PORT_VAULT;
    }
    /* Without a Flow cue, take the long way round both banks and
     * through the tunnel. Avoid cutting from a ferry into the same shot. */
    if(written)zone=last.kind==PORT_BRIDGE?(last.from==PORT_SEA?PORT_VAULT:PORT_SEA):
        last.kind==PORT_VAULT?PORT_CITY:PORT_BRIDGE;
    unsigned cam=zone==PORT_SEA ? 3 :
        zone==PORT_BRIDGE?2:zone==PORT_VAULT?0:(key>>8)%3;
    /* Pull back for echoes and rests. Bring the camera down to the
     * tracks as the pulse builds. Keep both decisions with this memory. */
    unsigned quiet=energy<=-2,rush=energy>=4;
    if(cam!=3){
        if(quiet)cam=zone==PORT_VAULT?0:2+(last.kind!=PORT_SEA && (key&1));
        if(rush)cam=(key>>4)&1;
    }
    unsigned fast=rush || (!written && !quiet && amb_walk_value(0)==WALK_BARS && amb_walk_value(1)<=2);
    return (port_site_t){key,zone,last.kind,cam,fast,quiet+2*rush};
}
static port_site_t port_next(port_site_t last,unsigned key,int energy)
{
    return port_plan(last,key,energy,0);
}
static int port_density(void);
static int flow_is_running(void);
static void port_cut(port_site_t site)
{
    port_run.site=site;port_run.cam=site.cam;port_run.bar=0;
}
/* Follow the transport through a long written intro or with Auto off. */
static __attribute__((noinline)) void port_bar(void)
{
    unsigned n=++port_run.bar;
    port_site_t s=port_run.site;
    if(n%(s.fast?2:4))return;
    unsigned r=amb_hash(s.key+n);
    if(n==12){
        port_cut(port_plan(s,r,port_density(),1));
        return;
    }
    /* In a long take, re-evaluate at complete four-bar boundaries so a
     * camera move never jumps back to its start midway through a shot. */
    if(!(n%4) && !flow_is_running())port_run.site.fast=port_density()>=4;
    r+=bono_mix.attacks[0]+2*bono_mix.attacks[2];
    unsigned cam=(port_run.cam+1+(r%3))%4;
    if(s.kind==PORT_SEA || s.from==PORT_SEA)
        cam=port_run.cam==3?1:(port_run.cam+1+(r&1))%3;
    else if(s.fast && n%4)cam=port_run.cam==0?1:0;
    else if(s.mood==1 && n==4)cam=port_run.cam==3?2:3;
    if(n==8 && s.kind==PORT_CITY && port_run.cam!=3)cam=3;
    port_run.cam=cam;
}
