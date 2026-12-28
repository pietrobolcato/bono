/* SPDX-License-Identifier: GPL-3.0-only
 * Exercise the actual controller, note renderer, Flow history and RGB565 display. */
#define BONO_TEST_MAIN bono_port_suite
#include "bono_test.c"
#undef main
static unsigned frame_crc(void)
{
    unsigned hash=2166136261u;
    for(unsigned i=0;i<240*240;i++)hash=(hash^host_screen[i])*16777619u;
    return hash;
}
static int same_site(port_site_t a,port_site_t b)
{
    return a.key==b.key && a.kind==b.kind && a.cam==b.cam && a.from==b.from && a.fast==b.fast && a.mood==b.mood;
}
static void test_memories(void)
{
    unsigned returns=0,album=0,nested=0,skips=0;
    for(unsigned scene=0;scene<=AMB_SCENE_COUNT;scene++){
        if(scene==AMB_SCENE_COUNT)custom_session();else amb_fixture_scene(scene);
        ambr.view=0;amb_controls.walk[3]=16;amb_controls.walk[4]=24;
        /* Never require Zen to have been visible when a source was heard. */
        ambr.zen=0;flow_reset();
        unsigned prior[256];
        for(unsigned i=0;i<256;i++){
            port_draw();
            prior[i]=frame_crc();
            for(unsigned n=0;n<4;n++)port_light[n]=(uint8_t)(i*13+n*19);
            ambr.step+=128;
            flow_point_t p=flow_forecast(1);
            if(p.phase==FLOW_RETURN){
                unsigned source=0;
                if(p.seat){
                    for(unsigned j=0;j<4;j++){
                        flow_point_t h=flow.album[j];
                        if(h.seat && h.seat==p.seat && h.hook==p.hook && h.sound==p.sound &&
                           same_site(p.film,h.film))source=1;
                    }
                    album++;
                }else{
                    unsigned d=amb_hash(amb.policy.seed+(flow.serial+1)*19333u);
                    flow_point_t original=flow.trail[2+(d>>17)%(flow.count-2)];
                    source=same_site(p.film,original.film);
                    nested+=original.phase==FLOW_RETURN;
                }
                assert(source);
                skips+=p.film.from!=flow.now.film.kind;
                returns++;
            }
            for(int n=0;n<8;n++)port_bar();
            flow_step(p);flow_apply(1);
            assert(same_site(port_run.site,p.film) && port_run.cam==p.film.cam && !port_run.bar);
            if(p.phase==FLOW_RETURN){
                port_draw();
                unsigned crc=frame_crc(),found=0;
                for(unsigned j=0;j<=i;j++)found|=crc==prior[j];
                assert(found);
            }
        }
    }
    assert(album && nested && skips);
    printf("Exact opening frame on %u Flow returns, %u album, %u nested, %u outside route\n",returns,album,nested,skips);
}
static void test_port_screen(void)
{
    amb_fixture_scene(0);ambr.view=0;amb_target(0);
    btn_down(B_HOME);press(B_ARP);btn_up(B_HOME);frame();
    assert(ambr.zen && ambr.zen_port==1);
    press(B_SCL);assert(ambr.zen && !ambr.zen_port);
    press(B_SCL);assert(ambr.zen && ambr.zen_port==1);
    press(B_SCL);press(B_SCL);
    btn_down(B_HOME);press(B_EDIT);btn_up(B_HOME);frame();assert(ambr.help);
    press(B_HOME);assert(ambr.zen && !ambr.help);
    press(B_HOME);assert(!ambr.zen);
    for(unsigned mode=0;mode<=2;mode++)for(unsigned mon=0;mon<2;mon++){
        ambr.zen_port=!!mode;amb_monitor_requested=mon;
        ambr.slot=9+mode*2+mon;ambr.overwrite=0;amb_save();
        assert(amb_occupied(ambr.slot));
        assert(amb_saved_song.compact.flags==(!!mode+2*mon));
        if(mode==2){
            /* Earlier previews stored Port as bit two, with monitor on bit one. */
            amb_saved_song.compact.flags=4+2*mon;
            assert(!st_save_tag(amb_object(ambr.slot),&amb_saved_song,amb_save_bytes,-1,&amb_capture_tag));
        }
        ambr.zen_port=0;amb_monitor_requested=0;
        assert(amb_recall(ambr.slot));
        assert(ambr.zen_port==!!mode && amb_monitor_requested==mon);
    }
    puts("Port / Grid / legacy Port, Help, exit and save with independent monitor PASS");
}
static void test_cameras(void)
{
    unsigned seen=0;
    for(int song_id=0;song_id<=AMB_SCENE_COUNT;song_id++){
        if(song_id==AMB_SCENE_COUNT)custom_session();else amb_fixture_scene(song_id);
        amb_walk_clock(WALK_BARS,0);
        unsigned places=0;
        for(int j=0;j<180;j++){
            port_draw();
            int k=port_run.site.kind;
            places|=1<<k;seen|=1<<(k*4+port_run.cam);
            if(!(j%12)){
                unsigned crc=frame_crc();
                bono_time.phase=FS*120u;port_draw();
                assert(crc!=frame_crc());bono_time.phase=0;
            }
            port_bar();
        }
        if(places!=15)fprintf(stderr,"scene %d places %x\n",song_id,places);
        assert(places==15);
    }
    fprintf(stderr,"cameras %04x\n",seen);assert(seen==65535);
    printf("%d factory arrangements and a custom session, all districts and cameras with Auto off PASS\n",AMB_SCENE_COUNT);
    for(int i=0;i<640;i++){
        unsigned r=amb_hash(i+43);
        port_cut((port_site_t){.key=r,.kind=i&3,.cam=(i>>2)&3});
        port_run.bar=i%12;amb.global[G_BPM]=i%2?40:240;
        bono_time.phase=r%(FS*240u);port_draw();
    }
}
/* Revisit a platform after a different shot has occupied the shared
 * display scratch buffer. Its sky, crowd and scarf move with film time. */
static void test_platform(void)
{
    unsigned weather=0;
    amb_fixture_scene(BONO_QUICKSILVER);
    bono_time.phase=0;
    for(unsigned i=0;i<64;i++){
        port_site_t platform={.key=amb_hash(123+i)&~32u,.kind=PORT_CITY,.cam=3};
        port_cut(platform);port_draw();
        weather|=1u<<lens.weather;
        unsigned start=frame_crc();
        bono_time.phase=FS*120u;port_draw();
        assert(frame_crc()!=start);
        port_cut((port_site_t){.key=i,.kind=PORT_VAULT,.cam=1});port_draw();
        bono_time.phase=0;
        port_cut(platform);port_draw();
        assert(frame_crc()==start);
    }
    assert(weather==15);
    puts("64 platforms, four skies and exact returns after a tunnel PASS");
}
static void test_harbour(void)
{
    /* Follow a fixed crane through a pan. The old projected width
     * would flip between two sizes as the camera moved sideways. */
    unsigned jumps=0;
    for(int c=0;c<=1;c++){
        lens.cam=c;lens.f=c?139:130;
        lens.h=c?580:250;
        lens.cs=pwave((c?47:17)+256,1024);
        lens.sn=pwave(c?47:17,1024);
        lens.d=17000;lens.amp=480;
        int last=0;
        for(int z=13000;z>=600;z-=10){
            int height=pcrane_height(z),old=-1;
            assert(height>=last && (!last || height<=last+2));last=height;
            for(int x=-420;x<=420;x+=7){
                lens.x=x;
                int q=clamp((proj(155,0,z).x-proj(0,0,z).x)*10,15,175);
                jumps+=old>=0 && old!=q;
                assert(height==pcrane_height(z));old=q;
            }
        }
    }
    assert(jumps);
    printf("Crane size changes at fixed depth during pans, old %u, new 0 PASS\n",jumps);
}
static void test_cut_timing(void)
{
    amb_fixture_scene(BONO_QUICKSILVER);
    ambr.solo=-1;
    bono_time.bar=48;assert(port_density()<0);
    bono_time.bar=64;assert(port_density()>=4);
    port_site_t s={.key=36,.kind=PORT_CITY,.cam=1};
    for(int mood=-5;mood<=5;mood+=10){
        port_site_t a=port_next(s,3421,mood);
        assert(a.fast==(mood>0) && a.mood==(mood>0?2:1));
        port_cut(a);
        unsigned first=port_run.cam;
        port_bar();assert(port_run.cam==first);
        port_bar();assert((port_run.cam!=first)==a.fast);
        unsigned second=port_run.cam;
        port_bar();assert(port_run.cam==second);
        port_bar();assert(port_run.cam!=second);
    }
    /* The same score in another user arrangement reacts to mute. */
    for(int k=0;k<4;k++)amb.layer[k].base[P_MUTE]=1;
    assert(port_density()<0);
    puts("Two- and four-bar edits, Quicksilver breakdown, drop and muted mix PASS");
}
int main(void)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();fm6_init();
    test_port_screen();test_memories();test_cameras();test_platform();test_harbour();test_cut_timing();
}
