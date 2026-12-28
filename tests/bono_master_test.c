/* SPDX-License-Identifier: GPL-3.0-only */
/* Panel ADC input, layer selection, real song recalls and final mix gain. */
#define BONO_TEST_MAIN bono_master_suite
#include "bono_test.c"

/* Feed the physical startup reader the discarded conversion, timeouts,
 * an out-of-range reading and the first valid reading after a timeout. */
enum { FM1_ADC_MASTER=4 };
static const int32_t readings[]={1023,-1,1024,64, 1023,-1,-1,-1,1023};
static unsigned read_index;
static int32_t fm1_adc_read(uint32_t channel)
{
    assert(channel==FM1_ADC_MASTER && read_index<sizeof readings/sizeof *readings);
    return readings[read_index++];
}
#include "../firmware/src/master.c"

static void check_panel_boot(void)
{
    master_boot();
    assert(read_index==4 && amb_live_master()==50 && song.master_q12==master_of_pot(50));
    master_boot();
    assert(read_index==8 && !amb_live_master() && !song.master_q12);
    master_poll();amb_prepare();
    assert(read_index==9 && !amb_live_master() && !song.master_q12);
}

static int level(unsigned target)
{
    return target?amb.layer[target-1].level:amb.master;
}

static void sweep(unsigned target,int from,int to)
{
    int dir=to>from?1:-1,prev=level(target);
    for(int p=from;p!=to;p+=dir){
        amb_master(p,0);
        int now=level(target);
        assert((now-prev)*dir>=0);
        /* Only a deliberate mix mute at the lower stop bypasses the cap. */
        if(!target && p<=16 && dir<0 && now!=prev)assert(!now);
        else assert(abs(now-prev)<=(target?2:9));
        prev=now;
    }
    amb_master(to,0);
}

/* Check the first block as well as steady state. A song's saved mix is
 * not permission to raise the listening level, including at the splash. */
static void check_listening_volume(void)
{
    unsigned stored=amb.master;
    for(int raw=0;raw<=1023;raw++){
        song.master_q12=2048;
        amb_master(raw,1);
        unsigned live=amb_live_master();
        assert(amb.master==stored && live<=154);
        if(raw<=16)assert(live==0);
        if(raw>=512)assert(live==154);
        assert(song.master_q12==master_of_pot(live));
        amb_prepare();assert(song.master_q12==master_of_pot(live));
    }
    amb_master(-1,1);assert(!song.master_q12);
    amb_master(1018,0);amb_prepare();assert(!song.master_q12 && !amb_live_master());
    amb_master(0,1);
    for(unsigned k=0;k<AMB_SCENE_COUNT;k++){
        amb_fixture_scene(k);amb_prepare();
        assert(!amb_live_master() && !song.master_q12);
    }
    amb_fixture_scene(0);
    ambr.slot=0;ambr.overwrite=0;amb_save();assert(amb_occupied(0));
    amb_master(120,0);unsigned quiet=amb_live_master();
    assert(quiet>90 && quiet<120);
    amb_target(1);amb_master(1023,0);amb_target(0);
    assert(amb_live_master()==quiet && amb.layer[0].level==127);
    assert(amb_recall(0) && amb.master==stored && amb_live_master()==quiet);
    amb_render(FS/2);assert(song.master_q12==master_of_pot(quiet));
    amb_master(0,0);amb_render(FS/2);
    assert(!song.master_q12);
    for(unsigned mode=0;mode<3;mode++){
        song.playing=1;recall_layers=mode;recall_length=0;
        assert(amb_recall(0));amb_recall_downbeat();
        for(unsigned n=0;n<64;n++){
            if(n && !(n%16) && amb_pending_ready)amb_recall_downbeat();
            if(recall_bar)amb_recall_mix(n);
            amb_prepare();assert(!song.master_q12 && !amb_live_master());
        }
        if(amb_pending_ready)amb_recall_downbeat();
        assert(!amb_pending_ready && amb.master==stored && !amb_live_master());
        song.playing=0;
    }
    amb_master(1023,0);assert(amb_live_master()==1023);
    amb_target(1);amb_master(21,0);amb_target(0);
    amb_master(0,0);assert(!amb_live_master());
    puts("MASTER cold start, ADC failure, all factory songs, layer isolation and user recalls PASS");
}

static void check_travel(void)
{
    /* A real pot can stop a few counts short of the ADC rails. Exercise
     * every possible initial position, with both directions of travel. */
    for(unsigned target=0;target<=4;target++){
        amb_target(target);
        int max=target?127:1023;
        for(int start=0;start<=1023;start++)for(int high=0;high<2;high++){
            int end=high?1011:12,other=1023-end,saved=(start*37+53)%(max+1);
            /* Exercise arbitrary saved gains after opening the listening limit.
             * Reposition with HOME, independently of the startup cap. */
            amb_target(0);amb_master(0,1);amb_master(1023,0);
            btn_down(B_HOME);amb_master(start,0);btn_up(B_HOME);
            amb_target(target);
            if(target)amb.layer[target-1].level=saved;else amb.master=saved;
            amb_master(-1,0);amb_master(1024,0);amb_master(start,0);
            assert(level(target)==saved);
            sweep(target,start,end);
            sweep(target,end,other);
            assert(level(target)==(high?0:max));
            sweep(target,other,512);
            /* The four-count input filter can lag the physical midpoint by three. */
            assert(abs(level(target)*2-max)<=(target?2:8));
            sweep(target,512,end);
            assert(level(target)==(high?max:0));
            for(int jitter=0;jitter<=12;jitter++){
                amb_master(high?1023-jitter:jitter,0);
                assert(level(target)==(high?max:0));
            }
        }
    }
}

/* A recall at equal gain must still start a fresh pickup curve. A mix
 * move made after queuing takes priority, even on the landing bar. */
static void check_pickup(void)
{
    ambr.view=0;amb_target(0);song.playing=0;
    amb_master(0,1);amb_master(1023,0);
    btn_down(B_HOME);amb_master(512,0);btn_up(B_HOME);
    amb_factory(3);
    amb_master(650,0);amb_master(512,0);
    assert(amb.master==797 && ambr.gain_target==0);
    amb_factory(3);
    assert(amb.master==797 && ambr.gain_target==255);
    amb_master(700,0);
    ambr.slot=0;ambr.overwrite=0;amb_save();assert(amb_occupied(0));
    unsigned saved=amb.master;
    assert(amb_recall(0) && amb.master==saved && ambr.gain_target==255);
    amb_master(704,0);song.playing=1;recall_layers=0;
    assert(amb_recall(0) && ambr.gain_target==255);
    amb_master(520,0);
    unsigned live=amb.master,origin=ambr.pot_origin;
    assert(live<saved && ambr.gain_target==0);
    amb_recall_downbeat();
    assert(amb.master==live && ambr.gain_target==0 && ambr.pot_origin==origin);
    song.playing=0;
    assert(amb_recall(0) && amb.master==saved);
}

static void check_during_recall(void)
{
    ambr.view=0;amb_target(0);
    for(int mode=0;mode<3;mode++){
        song.playing=0;amb_fixture_scene(3);
        amb_master(1002,1);song.playing=1;
        amb_stage_factory(0);
        recall_layers=mode;recall_length=0;amb_queue_recall();
        if(mode){amb_recall_downbeat();amb_recall_mix(0);amb_recall_mix(8);}
        amb_master(0,0);assert(amb.master==0);
        if(mode){
            for(int n=9;n<=48;n++){
                if(n%16==0)amb_recall_downbeat();
                amb_recall_mix(n);assert(amb.master==0);
            }
        }
        amb_recall_downbeat();
        assert(!amb_pending_ready && !amb.master);
        amb_master(1023,0);assert(amb.master==1023);
    }
    /* Outgoing tails can have a higher level than the incoming song. */
    ambr.piece_transition=1;ambr.piece_master=1000;amb.master=300;
    amb_master(0,0);
    assert(!ambr.piece_master && !amb.master);
    ambr.piece_transition=0;
}

/* Use the player's explicit REC path. Loading a slot or a factory fixture
 * directly must never lift a session limit. */
static void silver_volume(void)
{
    amb_fixture_scene(0);ambr.view=0;amb_target(0);song.playing=0;
    amb_master(512,1);assert(amb_live_master()==154);
    turn(EN_PRESET,BONO_QUICKSILVER-(int)AMB_SCENE_COUNT);assert(silver_offer(ambr.piece_preview));
    press(B_HOME);assert(amb_live_master()==154);
    turn(EN_PRESET,BONO_QUICKSILVER-(int)AMB_SCENE_COUNT);press(B_REC);
    assert(amb_live_master()==819);
    amb_render(FS/2);assert(song.master_q12==master_of_pot(819));
    amb_fixture_scene(0);assert(amb_live_master()==154);
    for(int i=0;i<=3;i++){
        amb_master(i==0?0:i==1?-1:i==2?70:512,1);
        if(i==3)amb_master(430,0);
        unsigned quiet=amb_live_master();
        turn(EN_PRESET,BONO_QUICKSILVER-(int)AMB_SCENE_COUNT);
        assert(ambr.piece_preview==BONO_QUICKSILVER && !silver_offer(ambr.piece_preview));
        press(B_REC);assert(amb_live_master()==quiet);
        amb_fixture_scene(0);
    }
    amb_master(512,1);
    song.playing=1;recall_layers=0;
    turn(EN_PRESET,BONO_QUICKSILVER-(int)AMB_SCENE_COUNT);assert(!silver_offer(ambr.piece_preview));
    press(B_REC);assert(amb_pending_ready);amb_recall_downbeat();
    assert(amb_live_master()==154);
    song.playing=0;amb_fixture_scene(0);
    amb_master(512,1);turn(EN_PRESET,BONO_QUICKSILVER-(int)AMB_SCENE_COUNT);press(B_REC);
    amb_master(0,0);assert(!amb_live_master());
    amb_master(1023,0);assert(amb_live_master()==1023);
    puts("Quicksilver 80% explicit stopped recall, cancel, physical level, mute, ADC failure and live recall PASS");
}

int main(void)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();
    check_panel_boot();
    check_listening_volume();
    memset(amb_nor,255,sizeof amb_nor);amb_init();
    silver_volume();
    memset(amb_nor,255,sizeof amb_nor);amb_init();
    ambr.view=0;amb_target(0);amb_master(900,1);amb_master(1021,0);
    amb_factory(3);assert(amb.master==797);
    amb_master(1021,0);assert(amb.master==797);
    amb_master(3,0);
    unsigned bottom=amb.master;
    amb_master(512,0);
    unsigned middle=amb.master;
    amb_master(1021,0);
    printf("Slip Cut 797 -> %u -> %u -> %u (1023 full scale)\n",bottom,middle,amb.master);fflush(stdout);
    assert(amb.master==1023 && middle==512 && !bottom);
    amb_render(FS/2);assert(song.master_q12==master_of_pot(1023));
    amb_master(5,0);amb_render(FS/2);assert(!song.master_q12);
    check_pickup();
    check_travel();
    check_during_recall();
    puts("MASTER and 4 layer levels, 1024 starts, both sweep directions, gain and recall PASS");
    return 0;
}
