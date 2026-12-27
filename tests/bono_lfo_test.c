/* SPDX-License-Identifier: GPL-3.0-only */
#define BONO_TEST_MAIN bono_suite
#include "bono_test.c"
#undef main
int main(void)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();fm6_init();amb_init();amb_fixture_scene(0);
    amb_layer_t *l=&amb.layer[0];amb_lfo_settings_t *b=&amb_controls.second[0];
    char s[24];
    ambr.target=1;ambr.edit_layer=0;ambr.view=0;
    assert(ride_kind(0));
    for(unsigned i=0;i<4;i++)assert(amb_knob_route(0,i)==ROUTE_COUNT);
    ambr.view=1;ambr.page=4;assert(bono_source(0));
    for(unsigned i=0;i<4;i++)assert(amb_knob_route(0,i)==ROUTE_COUNT);
    ambr.page=6;unsigned route=amb_knob_route(0,1);
    assert(route==ROUTE_EQ);
    /* Exercise the actual shortcut, then confirm that each HOME + LFO
     * selects its own lane and that disabling the last lane hides the badge. */
    b->depth=l->lfo_depth=amb_next_link[0]=0;
    for(int slot=0;slot<2;slot++){
        ambr.page=6;ambr.bank=0;
        turn(EN_K2,1);
        fm1_in.buttons|=1u<<panel.btn[B_HOME];press(B_LFO);fm1_in.buttons=0;frame();
        assert(ambr.page==3 && amb_lfo_page[0]==slot && amb_edit_dest(l)==ROUTE_EQ);
        turn(EN_K3,20);assert(amb_link_mask(0,ROUTE_EQ)==(slot?3:1));
    }
    turn(EN_K3,-60);assert(amb_link_mask(0,ROUTE_EQ)==1);
    press(B_LFO);turn(EN_K3,-60);assert(!amb_link_mask(0,ROUTE_EQ));
    ambr.page=4;ambr.last_edit_route[0]=ROUTE_EQ+1;amb_knob(3,-1);
    assert(ambr.last_edit_route[0]==ROUTE_COUNT+1);
    unsigned groove=amb_controls.groove[0],role=l->role;
    amb_controls.groove[0]=BONO_GRID;l->role=3;
    assert(amb_knob_route(0,1)==ROUTE_SPEED);
    l->role=role;amb_controls.groove[0]=groove;
    l->lfo_dest=b->dest=ROUTE_HOME_DENSITY;l->lfo_depth=60;b->depth=0;
    amb_controls.layer_thinning[0]=20;trk[0].lfo_val=-32767;
    assert(amb_link_mask(0,l->lfo_dest)==1);
    amb_link_value(0,l->lfo_dest,0,s);assert(!strcmp(s,"50%"));
    amb_link_value(0,l->lfo_dest,1,s);assert(!strcmp(s,"100%"));
    b->depth=40;amb_second[0].val=32767;
    assert(amb_link_mask(0,b->dest)==3);
    amb_link_value(0,b->dest,0,s);assert(!strcmp(s,"70%"));
    amb_link_value(0,b->dest,-1,s);assert(!strcmp(s,"30%"));
    assert(amb_controls.layer_thinning[0]==20);
    l->lfo_depth=0;assert(amb_link_mask(0,b->dest)==2);
    b->depth=0;assert(!amb_link_mask(0,b->dest));
    b->depth=60;b->dest=ROUTE_ARP_GATE;amb_controls.arp[0].gate=5;
    amb_link_value(0,b->dest,1,s);assert(!strcmp(s,"77%"));
    amb_link_value(0,b->dest,-1,s);assert(!strcmp(s,"23%"));
    /* Every named destination on every patch has two limits and a reading. */
    unsigned routes=0;
    for(unsigned role=0;role<NELEM(AMB_ROLE);role++)for(unsigned patch=0;patch<(role==6?NELEM(N_AS_SOURCE):amb_patch_count(role));patch++){
        amb_patch(0,role,role==6?0:patch);
        if(role==6)l->base[P_E0]=patch;
        amb_base_revision[0]++;
        for(int generated=0;generated<2;generated++){
            l->generated=generated;
            for(unsigned r=0;r<ROUTE_COUNT;r++)if(amb_route_name(l,r)){
                l->lfo_dest=b->dest=r;l->lfo_depth=b->depth=100;
                trk[0].lfo_val=amb_second[0].val=32767;
                amb_prepare();
                for(int edge=-1;edge<=1;edge++){
                    memset(s,255,sizeof s);amb_link_value(0,r,edge,s);
                    assert(memchr(s,0,sizeof s) && s[0]);
                }
                routes++;
            }
        }
    }
    printf("PASS %u linked controls, two-slot limits, switches and saved base values.\n",routes);
}
