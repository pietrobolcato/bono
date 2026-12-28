/* SPDX-License-Identifier: GPL-3.0-only */
#define AMB_MAIN unused_amb_main
#include "amb_native_test.c"

static void check_held_home(void)
{
    amb_factory(AMB_SCENE_GARDEN);
    ambr.view=0;
    for(unsigned target=0;target<5;target++){
        amb_target(target);
        amb_piece_t saved=amb;
        amb_song_controls_t controls=amb_controls;
        char label[16],value[24];
        btn_down(B_HOME);frame();
        for(unsigned k=0;k<4;k++){
            amb_knob_value(k,label,value);
            if(!target){
                static const char *const master[]={"LOW EQ","ECHO","MID EQ","TEMPO"};
                assert(!strcmp(label,master[k]));
                turn(EN_K1+k,1);
                assert(ambr.home_used && !memcmp(&controls,&amb_controls,sizeof controls));
                if(k==0 || k==2)assert(amb.eq[k/2]==saved.eq[k/2]+1);
                if(k==1)assert(amb.global[G_DMIX]==saved.global[G_DMIX]+4);
                if(k==3){
                    assert(amb.global[G_BPM]==saved.global[G_BPM]+1);
                    amb_knob(3,200);amb_knob_value(3,label,value);
                    assert(!strcmp(value,"140 BPM"));
                    amb_knob(3,-200);amb_knob_value(3,label,value);
                    assert(!strcmp(value,"40 BPM"));
                }
                continue;
            }
            if(k==2)assert(!strcmp(label,"MID EQ"));
            if(k==3)assert(!strcmp(label,"DRIVE"));
            if(k==1)continue;
            turn(EN_K1+k,1);
            assert(ambr.home_used && !memcmp(&controls,&amb_controls,sizeof controls));
            if(k==2)assert((target?amb.layer_eq[target-1][1]:amb.eq[1])==
                           (target?saved.layer_eq[target-1][1]:saved.eq[1])+1);
            if(k==3)assert(amb.layer[target-1].base[P_DIST]==saved.layer[target-1].base[P_DIST]+2);
            if(k==0){
                if(!strcmp(label,"LOW EQ"))assert(amb.layer_eq[target-1][0]==saved.layer_eq[target-1][0]+1);
                else assert(!strcmp(label,"ATTACK") && amb.layer[target-1].base[P_ATK]==saved.layer[target-1].base[P_ATK]+2);
            }
        }
        btn_up(B_HOME);frame();
        amb_knob_value(1,label,value);assert(!strcmp(label,"DENSITY") && ambr.target==target);
        if(!target){
            assert(!memcmp(saved.layer,amb.layer,sizeof amb.layer));
            assert(!memcmp(saved.layer_eq,amb.layer_eq,sizeof amb.layer_eq));
            assert(!memcmp(saved.grain,amb.grain,sizeof amb.grain));
        }else for(unsigned k=0;k<4;k++)assert(!memcmp(saved.layer[k].macro,amb.layer[k].macro,4));
        amb=saved;
    }
    amb_target(1);
    for(unsigned role=0;role<8;role++){
        amb_patch(0,role,0);
        if(role==6)amb.layer[0].base[P_E1]=3;
        btn_down(B_HOME);frame();
        char label[16],value[24];
        amb_knob_value(0,label,value);
        assert(!strcmp(label,role==4 || role==6?"LOW EQ":"ATTACK"));
        amb_knob(0,200);amb_knob_value(0,label,value);
        assert(!strcmp(value,role==4 || role==6?"18dB":"100%"));
        amb_knob(0,-200);amb_knob_value(0,label,value);
        assert(!strcmp(value,role==4 || role==6?"-24dB":"0%"));
        assert(ambr.last_edit_route[0]==1+(role==4 || role==6?ROUTE_EQ:amb_param_route(P_ATK)));
        btn_up(B_HOME);frame();
    }
}
static void set_travel(int style)
{
    ambr.view=2;ambr.page=7;timing_tab=0;
    amb_walk_adjust(4,style-(int)amb_journey_style());
    amb_walk_clock(WALK_MINUTES,1);
    amb_walk_adjust(1,5);amb_walk_adjust(2,3);amb_walk_adjust(3,4);
    amb_lane_adjust(0,0,1);amb_lane_adjust(0,1,2);amb_lane_adjust(0,2,5);
    amb_lane_adjust(1,0,1);amb_lane_adjust(1,1,1);amb_lane_adjust(1,3,7);
    ambr.page=6;
    amb_knob(0,-1);amb_knob(2,-1);
}
static void recall_factory(unsigned scene)
{
    ambr.view=0;ambr.piece_preview=(uint8_t)scene;
    amb_rec();
}
static void check_defaults(void)
{
    assert(!memcmp(&amb_controls,&amb_factory_controls,sizeof amb_controls));
    assert(!amb_monitor_requested && ambr.zen_port);
    for(unsigned i=0;i<4;i++)assert(!amb_bar_octave[i] && !amb_octave_delta(i+1));
}
static void check_manual_density(void)
{
    amb_fixture_scene(0);
    amb_layer_t *layer=&amb.layer[0];
    layer->generated=0;layer->speed=0;layer->base[P_MUTE]=0;
    for(unsigned n=0;n<16;n++){layer->notes[n]=60+n;layer->velocity[n]=90;}
    amb_layer_t original=*layer;
    trk[0].engine=layer->engine;
    for(int thinning=0;thinning<=100;thinning+=50){
        amb_controls.thinning=thinning;
        unsigned count=0;
        for(unsigned step=0;step<512;step++){
            amb_release(0);
            amb_layer_step(0,step,0);
            count+=ambr.held_n[0]!=0;
        }
        if(thinning==0)assert(count==512);
        if(thinning==50)assert(count>200 && count<312);
        if(thinning==100)assert(count==0);
    }
    assert(!memcmp(layer,&original,sizeof original));
}
int main(void)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();
    settings_fresh();
    assert(amb_theme()==THEME_TE_DARK);
    for(unsigned choice=0;choice<THEME_COUNT;choice++){
        persist_t saved={0};
        favorites.factory[15][14]=(uint8_t)choice;
        settings_export(&saved);
        settings_fresh();
        assert(settings_import(&saved,sizeof saved));
        assert(amb_theme()==choice);
    }
    favorites.factory[15][14]=THEME_DIETER;
    check_held_home();
    check_manual_density();
    const unsigned scene=AMB_SCENE_GARDEN;
    amb_factory(scene);
    check_defaults();
    /* New songs retain their own gains when a physical pot is first sampled. */
    unsigned factory_master=amb.master;
    amb_master(117,1);assert(amb.master==factory_master);
    ambr.view=0;amb_target(0);
    int echo=amb.global[G_DMIX];
    assert(!amb_controls.thinning);
    for(unsigned step=0;step<1024;step++)assert(amb_keep_onset(0,step));
    amb_knob(1,-25);
    assert(amb_controls.thinning==50 && amb.global[G_DMIX]==echo);
    unsigned kept=0;
    for(unsigned step=0;step<1024;step++)kept+=amb_keep_onset(0,step);
    assert(kept>435 && kept<590);
    btn_down(B_HOME);frame();turn(EN_K2,echo>48?-1:1);btn_up(B_HOME);frame();
    assert(amb.global[G_DMIX]!=echo && amb_controls.thinning==50 && !ambr.view);
    amb_knob(1,-100);
    for(unsigned step=0;step<1024;step++)assert(!amb_keep_onset(0,step));
    amb_knob(1,25);
    set_travel(1);
    amb_target(0);amb_master(225,0);assert(amb.master==factory_master+(108*(1023-factory_master)+453)/906);
    ambr.view=0;amb_target(1);
    unsigned layer_level=amb.layer[0].level;
    amb_master(141,0);assert(amb.layer[0].level<layer_level);
    amb.layer[0].base[P_REV]=77;amb.layer[0].macro[2]=117;
    amb.layer[0].generated=0;amb.layer[0].notes[2]=66;amb.layer[0].velocity[2]=104;
    amb.layer[0].base[P_MUTE]=1;amb.layer[0].solo_plus1=3;ambr.solo=2;
    amb.layer[3].reserved=0xa5;
    amb.eq[1]=-4;amb.layer_eq[1][2]=7;amb.grain[1][3]=62;
    amb.layer[1].lfo_depth=23;amb.layer[1].lfo_dest=3;
    amb.global[G_BPM]=97;amb.global[G_DFDBK]=74;amb.release_ms=15250;
    amb.key=8;amb.scale=2;amb.evolve[0]=70;
    amb.policy.active[1]=7;amb.policy.variation=62;
    amb_bar_octave[0]=-2;amb_bar_octave[3]=1;amb_monitor_requested=1;ambr.zen_port=1;
    amb_theme_turn(1);
    amb_piece_t a=amb;
    amb_song_controls_t controls=amb_controls;
    ambr.slot=0;amb_save();
    st_hdr_t hdr;assert(!st_head(amb_object(0),0,&hdr) && hdr.len==1460);

    /* The factory gesture must reload authoring defaults regardless of the
     * user's last state. Changing device theme survives song changes. */
    recall_factory(AMB_SCENE_LAST_TRAM);check_defaults();assert(amb_theme()==1);
    assert(amb.master!=a.master && amb.global[G_BPM]!=97);
    amb_theme_turn(1);
    ambr.slot=1;amb_save();
    assert(amb_recall(0) && !memcmp(&amb,&a,sizeof a));
    assert(amb_controls.thinning==50);
    assert(!memcmp(amb_controls.walk,controls.walk,6) && !memcmp(amb_controls.lanes,controls.lanes,6));
    assert(amb_bar_octave[0]==-2 && amb_bar_octave[3]==1 && amb_monitor_requested && ambr.zen_port);
    assert(amb_theme()==2 && ambr.solo==2 && amb_sound_locks()==5);
    song.playing=1;assert(amb_recall(1));assert(amb.global[G_BPM]==97);
    ambr.step=16;amb_step();check_defaults();song.playing=0;
    /* Cold recall after runtime state is reinitialised. */
    amb_init();assert(amb_recall(0) && !memcmp(&amb,&a,sizeof a));assert(amb_theme()==2);
    assert(amb_bar_octave[0]==-2 && amb_monitor_requested);
    /* A naked pre-upgrade v5 import never inherits the current song. */
    assert(!st_save(amb_object(2),&a,sizeof a) && amb_recall(2));
    assert(!memcmp(&amb,&a,sizeof a));check_defaults();
    /* Both old and new full-capacity takes must fit unchanged. */
    amb_patch(0,6,0);amb.layer[0].base[P_E0]=AMB_MIC_SOURCE;
    amb_take_t *t=amb_current_take();
    t->format=1;t->root=60;t->length=AMB_TAKE_FRAMES;t->period_q8=0;
    for(unsigned b=0;b<AMB_TAKE_BLOCKS;b++){
        memset(t->block[b],(uint8_t)b,10);t->block[b][1]=1+(b%64);
    }
    amb_take_song_t old={.piece=amb,.take=*t};
    assert(!st_save(amb_object(3),&old,sizeof old));
    set_travel(0);ambr.slot=4;amb_save();
    assert(!st_head(amb_object(4),0,&hdr) && hdr.len==3668);
    memset(amb_current_take(),0,sizeof *t);assert(amb_recall(4));
    assert(amb_journey_style()==0 && !memcmp(amb_current_take(),&old.take,sizeof old.take));
    assert(amb_recall(3));check_defaults();assert(!memcmp(amb_current_take(),&old.take,sizeof old.take));
    /* A queued save owns the values at the SAVE gesture, including its trailer. */
    ambr.slot=5;amb_bar_octave[0]=2;ambr.zen_port=1;song.playing=1;
    amb_save();assert(amb_save_slot==6);
    amb_bar_octave[0]=-2;ambr.zen_port=0;song.playing=0;
    amb_commit_snapshot();assert(amb_recall(5));
    assert(amb_bar_octave[0]==2 && ambr.zen_port);
    /* Checksum-valid objects with a malformed trailer must not install. */
    /* Extended takes carry layer density after the complete recording.
     * Non-default controls must round-trip without touching the audio data. */
    amb_controls.layer_thinning[2]=63;ambr.slot=6;amb_save();
    assert(!st_head(amb_object(6),0,&hdr) && hdr.len==3672);
    amb_controls.layer_thinning[2]=0;
    assert(amb_recall(6) && amb_controls.layer_thinning[2]==63);
    assert(!memcmp(amb_current_take(),&old.take,sizeof old.take));
    amb_controls.filter[2]=38;amb_controls.ceiling=-2;amb_controls.release=1;
    ambr.overwrite=1;amb_save();
    assert(!st_head(amb_object(6),1,&hdr) && hdr.len==3680);
    amb_controls.filter[2]=0;amb_controls.ceiling=amb_controls.release=0;
    assert(amb_recall(6) && amb_controls.filter[2]==38 && lim_ceiling==8231 && lim_shift==14);
    assert(!memcmp(amb_current_take(),&old.take,sizeof old.take));
    amb_saved_song.extended.octave[0]=7;
    assert(!st_save(amb_object(6),&amb_saved_song,sizeof amb_saved_song));
    assert(!amb_recall(6) && amb_bar_octave[0]==2 && ambr.zen_port);
    song.playing=0;recall_factory(AMB_SCENE_ANALOG_DAYS);
    assert(amb_journey_style()==1 && amb_walk_value(0)==WALK_BARS);
    amb_walk_adjust(4,1);ambr.slot=7;amb_save();
    recall_factory(AMB_SCENE_GARDEN);check_defaults();
    song.playing=1;recall_factory(AMB_SCENE_ANALOG_DAYS);
    assert(amb_pending_ready && amb_journey_style()==0);
    ambr.step=16;amb_step();assert(amb_journey_style()==1);
    song.playing=0;assert(amb_recall(7) && amb_journey_style()==2);
    puts("PASS song-specific controls, gains, all 4 layers, factory defaults, queued/cold recall, independent theme, old raw saves and maximum-length takes.");
}
