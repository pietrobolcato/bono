/* SPDX-License-Identifier: GPL-3.0-only */
#define BONO_TEST_MAIN bono_suite
#include "bono_test.c"
#undef main
static void route_test(unsigned scene,unsigned seed,unsigned memory)
{
    if(scene==4)custom_session();else amb_fixture_scene(scene);
    ambr.view=0;amb.policy.seed=seed;amb_controls.walk[4]=4+memory;
    flow_point_t trail[8]={0};
    unsigned returns=0,hot=0,cool=0,seen=0;
    for(unsigned n=0;n<256;n++){
        flow_point_t p=flow_forecast(1);
        assert(p.x>=-8 && p.x<=8 && p.y>=-8 && p.y<=8);
        if(p.phase==FLOW_RETURN){
            int found=0;
            for(unsigned j=0;j<8;j++)
                if(p.kit==trail[j].kit && p.sub==trail[j].sub && p.hook==trail[j].hook && p.fx==trail[j].fx)found=1;
            if(p.seat){
                found=0;
                for(unsigned j=0;j<4;j++){
                    flow_point_t *h=&flow.album[j];
                    if(p.seat==h->seat && p.hook==h->hook && p.role==h->role &&
                       p.sound==h->sound && p.fx==h->fx && p.window==h->window)found=1;
                }
            }
            assert(found && memory);
            returns++;
        }
        trail[n%8]=flow.now;
        assert(p.kit<6 && p.sub<6 && p.hook<6);
        hot+=p.y>3;cool+=p.y< -3;seen|=1u<<p.kit;
        flow_step(p);
        assert(flow.now.x==p.x && flow.now.y==p.y);
    }
    assert(hot && cool && __builtin_popcount(seen)>=4 && (!!memory==!!returns));
}
static void flow_live_test(void)
{
    custom_session();ambr.view=0;
    amb_layer_t bass=amb.layer[1],written=amb.layer[0];
    uint8_t source=amb_controls.groove[1];
    amb_controls.walk[5]|=4;
    for(int i=0;i<64;i++){
        flow_step(flow_forecast(1));
        flow_apply(1);
        assert(amb_controls.groove[1]==source && !amb_controls.groove_shift[2]);
        assert(!memcmp(&amb.layer[1],&bass,sizeof bass));
        assert(!memcmp(&amb.layer[0],&written,sizeof written));
    }
    amb_fixture_scene(0);ambr.view=0;press(B_GLO);
    amb_knob(3,-1);
    flow.explore=1;flow.aim=flow.now;amb_knob(0,-20);amb_knob(1,8);
    assert(flow.aim.x==-8 && flow.aim.y==8 && !flow.serial);
    song.playing=1;press(B_REC);
    assert(flow.pending==2 && !flow.serial && amb_controls.groove[0]==1);
    flow_boundary();assert(flow.now.kit==3 && flow.stage==2 && flow.serial==1);
    assert(amb_controls.groove[0]==13 && amb_controls.groove[1]==2);
    flow_boundary();assert(amb_controls.groove[1]==14);
    flow_boundary();assert(!flow.stage && !amb_walk_value(0));
    flow_edit(0);
    for(int i=0;i<4;i++){
        flow_point_t next=flow_forecast(1);next.kit=2;
        flow_step(next);flow_apply(1);assert(amb_controls.groove[0]==13);
    }
    flow_point_t next=flow_forecast(1);next.kit=2;
    flow_step(next);flow_apply(1);assert(amb_controls.groove[0]==9);
    song.playing=0;
    puts("Live queue, kit before bass, written notes, My grid Keep, four-move edit protection and bass lock PASS");
}
static void flow_scopes_test(void)
{
    amb_fixture_scene(0);ambr.view=0;
    for(unsigned i=0;i<32;i++){
        flow_point_t far=flow_forecast(4);
        for(int j=0;j<4;j++)flow_step(flow_forecast(1));
        assert(!memcmp(&flow.now,&far,sizeof far));
    }
    amb_fixture_scene(0);ambr.view=0;
    bono_mix_scope(BONO_GROOVE);
    unsigned mask=0;
    for(unsigned i=0;i<128;i++){
        flow_step(flow_forecast(1));flow_apply(1);
        mask|=1u<<((amb_controls.groove[0]-1)/4);
        for(unsigned k=0;k<4;k++)assert(amb.layer[k].patch==amb_reset_piece.layer[k].patch);
    }
    assert(mask==63);
    bono_mix_scope(1);
    uint8_t sources[4];memcpy(sources,amb_controls.groove,4);
    for(unsigned i=0;i<32;i++){
        flow_step(flow_forecast(1));flow_apply(1);
        assert(!memcmp(sources,amb_controls.groove,4));
    }
    flow.blocked=0;flow.now.y=7;flow.now.fx=FLOW_FILTER;
    amb_prepare();assert(flow.filter[2]>0);
    amb_controls.walk[5]|=8;
    for(unsigned i=0;i<512;i++)amb_prepare();
    assert(!flow.filter[2] && !flow.send[2]);
    amb_fixture_scene(8);ambr.view=2;ambr.page=7;timing_tab=0;
    amb_walk_clock(WALK_BARS,0);amb_knob(1,300);
    assert(amb_walk_value(1)==512 && amb_walk_value(2)==512);
    amb_knob(0,1);assert(amb_walk_unit()==WALK_SECONDS && !amb_walk_value(0));
    amb_knob(0,2);assert(amb_walk_unit()==WALK_HOURS && !amb_walk_value(0));
    puts("Four-stop forecasts, six families, Groove and Sounds scopes, Auto FX bypass and custom timing PASS");
}
/* Pulse and bass must both get through, regardless of panel order.
 * Check what reached the mixer, not just the offered destination. */
static void endless_test(void)
{
    for(unsigned scene=0;scene<9;scene++){
        if(scene>=4 && scene<=6)continue;
        for(unsigned r=0;r<4;r++){
            amb_fixture_scene(scene);ambr.view=0;
            amb.policy.seed+=r*71;
            amb_controls.walk[4]=r?21:4;
            if(r){
                amb_layer_t tmp=amb.layer[r];amb.layer[r]=amb.layer[0];amb.layer[0]=tmp;
                uint8_t g=amb_controls.groove[r];
                amb_controls.groove[r]=amb_controls.groove[0];amb_controls.groove[0]=g;
                flow_reset();
            }
            unsigned kit=0,bass=0,voices=0,oldkit=0,oldbass=0,wait=0,waitbass=0;
            for(unsigned i=0;i<128;i++){
                ambr.step+=128;flow_step(flow_forecast(1));flow_apply(1);
                unsigned j=r==1?0:1;
                assert(amb.layer[r].role==4 && amb.layer[j].role==3);
                kit|=1u<<amb.layer[r].patch;bass|=1u<<amb.layer[j].patch;
                if(amb.layer[r].patch!=oldkit){oldkit=amb.layer[r].patch;wait=0;}
                if(amb.layer[j].patch!=oldbass){oldbass=amb.layer[j].patch;waitbass=0;}
                if(++wait>22 || ++waitbass>22){
                    fprintf(stderr,"stuck scene %u order %u offer %u kit %u bass %u guest %u blocked %u hand %u/%u\n",scene,r,i,wait,waitbass,bono_mix.guest,flow.blocked,ambr.handoff[r],ambr.handoff[j]);
                    assert(0);
                }
                voices|=1u<<amb.layer[r==2?0:2].role;
            }
            assert(__builtin_popcount(kit)>=5 && __builtin_popcount(bass)>=4);
            if(__builtin_popcount(voices)<2)fprintf(stderr,"no guest scene %u order %u voices %x\n",scene,r,voices);
            assert(__builtin_popcount(voices)>=2);
        }
    }
    puts("Endless drum, bass and foreground evolution across six starts and four layer orders PASS");
}
/* A return must reproduce a hook and patch which were actually on a layer
 * several moves ago. A guest or a lock still takes precedence over memory. */
static void recalled_voice_test(void)
{
    enum { STEPS=512 };
    unsigned switched=0,verified=0,held=0;
    for(unsigned scene=0;scene<9;scene++){
        if(scene==4)continue;
        amb_fixture_scene(scene);ambr.view=0;amb_controls.walk[4]=24;
        uint8_t source[STEPS][4],role[STEPS][4],patch[STEPS][4];
        for(unsigned i=0;i<STEPS;i++){
            for(unsigned k=0;k<4;k++){
                source[i][k]=amb_controls.groove[k];
                role[i][k]=amb.layer[k].role;
                patch[i][k]=amb.layer[k].patch;
            }
            ambr.step+=192;
            flow_point_t p=flow_forecast(1);
            flow_step(p);flow_apply(1);
            if(!p.seat)continue;
            assert(p.phase==FLOW_RETURN && p.seat<=4 && p.sound);
            unsigned k=p.seat-1,found=0;
            for(unsigned j=0;j+8<i;j++)
                if(source[j][k]==4*p.hook+3 && role[j][k]==p.role && patch[j][k]+1==p.sound)found++;
            assert(found);
            if((flow.blocked&(1u<<k)) || p.seat==bono_mix.guest || p.role!=amb.layer[k].role)continue;
            assert(amb_controls.groove[k]==4*p.hook+3);
            /* Keep the first voice after a break, including on a return. */
            if(flow.trail[0].phase==FLOW_SPACE){
                assert(amb.layer[k].patch==patch[i][k]);
                held++;
                continue;
            }
            assert(amb.layer[k].patch+1==p.sound);
            verified++;
            if(amb.layer[k].patch!=patch[i][k])switched++;
        }
    }
    assert(switched>=16 && held);
    printf("Endless recalled %u earlier hook and patch pairs, %u restored a different patch, %u post-break holds PASS\n",verified,switched,held);
}
int main(void)
{
    for(unsigned t=0;t<FS*240u;t++)
        assert(bono_bar_fraction(t)==((uint64_t)t<<16)/(FS*240u));
    puts("All 10,584,000 bar phases match the 64-bit clock PASS");
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();fm6_init();
    for(unsigned i=0;i<9;i++)for(unsigned n=0;n<12;n++)route_test(i,i*31u+n*173u,n?17:0);
    puts("108 paths, 27,648 decisions, tension/release, motif memory and zero-memory mode PASS");
    amb_fixture_scene(8);ambr.view=0;press(B_GLO);
    assert(flow_page());amb_knob(3,-1);assert(!amb_walk_value(0));
    flow_point_t origin=flow.now;
    turn(EN_SELECT,2);assert(flow.pick==2);
    flow_point_t expect=flow_forecast(2);press(B_REC);
    assert(!flow.pick && flow.now.x==expect.x && flow.now.y==expect.y);
    turn(EN_SELECT,-1);press(B_REC);assert(flow.now.x==origin.x && flow.now.y==origin.y);
    amb_knob(0,-5);amb_knob(1,-5);amb_knob(2,-30);
    assert(!flow_memory() && !flow_change() && !amb_walk_value(0));
    amb_knob(3,1);assert(amb_walk_value(1)==16 && amb_walk_value(2)==32);
    ambr.view=3;ambr.slot=0;ambr.overwrite=1;amb_save();
    amb_fixture_scene(1);assert(amb_read_slot(0)>0);amb_install(&amb_pending);
    assert(!flow_memory() && !flow_change() && !flow.serial);
    puts("Compass preview, jump, history, edit, save and recall PASS");
    flow_live_test();flow_scopes_test();endless_test();recalled_voice_test();
    return 0;
}
