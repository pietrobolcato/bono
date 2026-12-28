/* SPDX-License-Identifier: GPL-3.0-only
 * A film address belongs to the musical point, independent of the active
 * screen. A return copies the source verbatim, even across districts. */
enum { PORT_CITY, PORT_BRIDGE, PORT_SEA, PORT_VAULT };
typedef struct {
    uint32_t key;
    uint8_t kind,from,cam,fast;
} port_site_t;
static volatile uint8_t port_light[4];
static struct {
    port_site_t site;
    uint8_t bar,cam;
} port_run;
static port_site_t port_next(port_site_t last,unsigned key,int energy)
{
    unsigned zone;
    switch(last.kind){
    case PORT_SEA:zone=PORT_BRIDGE;break;
    case PORT_BRIDGE:zone=last.from==PORT_SEA?(energy>3?PORT_VAULT:PORT_CITY):
        last.from==PORT_VAULT || energy<2 || key&1?PORT_SEA:PORT_VAULT;break;
    case PORT_VAULT:zone=last.from==PORT_BRIDGE?PORT_CITY:PORT_BRIDGE;break;
    default:zone=last.from==PORT_VAULT || energy<3 || key&2?PORT_BRIDGE:PORT_VAULT;
    }
    unsigned cam=zone==PORT_SEA || last.kind==PORT_SEA ? 3 :
        zone==PORT_BRIDGE?2:zone==PORT_VAULT?0:(key>>8)%3;
    /* Store the framing speed with the address, including across pace edits. */
    return (port_site_t){key,zone,last.kind,cam,amb_walk_value(0)==WALK_BARS && amb_walk_value(1)<=2};
}
static void port_cut(port_site_t site)
{
    port_run.site=site;port_run.cam=site.cam;port_run.bar=0;
}
/* Follow the transport through a long written intro or with Auto off. */
static __attribute__((noinline)) void port_bar(void)
{
    unsigned n=++port_run.bar;
    port_site_t s=port_run.site;
    if(n==2 && s.fast){port_run.cam=(s.cam+1+(s.key&1))%3;return;}
    if(n%4)return;
    unsigned r=amb_hash(s.key+n);
    if(n==12){
        /* An extended instrumental passage tours both banks before it
         * starts a new loop. Memory cuts always supersede this itinerary. */
        port_cut(port_next(s,r,s.from==PORT_SEA?5:0));
        return;
    }
    r+=bono_mix.attacks[0]+2*bono_mix.attacks[2];
    unsigned cam=(port_run.cam+1+(r%3))%4;
    if(s.kind==PORT_SEA || s.from==PORT_SEA)
        cam=port_run.cam==3?1:(port_run.cam+1+(r&1))%3;
    if(n==8 && s.kind==PORT_CITY && port_run.cam!=3)cam=3;
    port_run.cam=cam;
}
