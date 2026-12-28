/* SPDX-License-Identifier: GPL-3.0-only */
#define BONO_TEST_MAIN bono_suite
#include "bono_test.c"
#undef main

static void elect(unsigned k)
{
    amb_target(k+1);
    ambr.view=1;ambr.page=4;ambr.edit_layer=k;ambr.bank=0;
    amb_controls.groove[k]=0;
    turn(EN_PRESET,-1);assert(bono_source(k)==BONO_GRID);
    turn(EN_PRESET,-1);
}
int main(void)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();fm6_init();amb_init();
    /* Compare decoded timing and gesture values to the first six banks in
     * 6d7f9dd4. Their dictionary offsets and compression have changed. */
    uint32_t legacy_events=2166136261u;
    uint64_t wire_set=0;
    assert(NELEM(bono_token)>=4972);
    for(unsigned i=0;i<4972;i++){
        uint32_t event=bono_phase[i]|((uint32_t)bono_gesture(i).code<<16)
                                     |((uint32_t)bono_gesture(i).value<<24);
        legacy_events=(legacy_events^event)*16777619u;
    }
    assert(legacy_events==0x29c38081u);
    for(unsigned g=0;g<NELEM(bono_patterns);g++){
        unsigned code=bono_wire_source(g);
        assert(code<NELEM(bono_patterns) && !(wire_set&(1ull<<code)));
        wire_set|=1ull<<code;
    }
    assert(wire_set==(1ull<<NELEM(bono_patterns))-1);
    assert(bono_wire_source(BONO_SILVER)==31 && bono_wire_source(BONO_MOON_ACID)==36);
    for(unsigned i=0;i<96;i++){
        acid_line_t a=acid_score(BONO_MOON_ACID,i),b=acid_score(BONO_SILVER,i),old=silver_bar(i);
        assert(!memcmp(&b,&old,sizeof b));
        if(i>=56 && i<68)assert(!a.density);
        if(i>=68 && i<80)assert(a.density);
    }
    /* Quicksilver stays at its original index. It opens directly on an
     * editable Acid source, including after a normal user slot recall. */
    assert(BONO_QUICKSILVER==9 && amb_next_piece(0,-1)==BONO_HORIZON);
    turn(EN_PRESET,BONO_QUICKSILVER-(int)AMB_SCENE_COUNT);assert(ambr.piece_preview==BONO_QUICKSILVER);
    press(B_REC);assert(amb.global[G_BPM]==129 && amb.key==5 && amb_valid(&amb));
    assert(flow.opening==96 && flow_pace()==3 && amb_walk_value(0));
    assert(amb_controls.groove[0]==25 && amb_controls.groove[1]==26 && amb_controls.groove[3]==28);
    acid_line_t opening={3,2,12,0},heard=acid_current(2);
    assert(acid_active(2) && amb_acid(amb.layer+2) && !memcmp(&opening,&heard,sizeof opening));
    turn(EN_SELECT,3);press(B_SEQ);
    assert(ambr.edit_layer==2 && ambr.view==1 && ambr.page==4);
    assert(amb_screen_card(&amb.layer[2])==H_acid_line && amb_help_pages(NULL)==5);
    for(unsigned k=0;k<4;k++)assert(amb_knob_card(&amb.layer[2],k)==H_acid_line+1+k);
    press(B_HOME);
    ambr.view=3;ambr.slot=12;amb_save();assert(amb_occupied(12));
    amb_fixture_scene(0);assert(amb_recall(12));
    heard=acid_current(2);assert(acid_active(2) && !memcmp(&opening,&heard,sizeof opening));
    assert(bono_source(2)==BONO_SILVER && amb_controls.groove[1]==26);
    for(unsigned b=0;b<96;b++){
        acid_line_t s=silver_bar(b);
        assert(s.phrase && s.phrase<=7 && s.density<=16 && s.slide<=100 && s.accent<=100);
    }
    assert(!silver_bar(49).density && silver_bar(64).density==14);
    acid_part[2].live=silver_bar(49);
    acid_turn(2,1,1);
    assert(bono_source(2)==BONO_ACID && acid_current(2).density==1);
    amb_fixture_scene(BONO_GLASS_BUOY);
    elect(0);assert(bono_source(0)==32);
    elect(3);assert(bono_source(3)==32);
    amb_patch(2,7,1);
    amb_layer_t *l=&amb.layer[2];
    elect(2);assert(bono_source(2)==BONO_ACID);
    assert(amb_acid(l) && !l->notes[0]);
    assert(bono_wire_source(BONO_GRID)==17 && bono_wire_source(24)==25 && bono_wire_source(BONO_ACID)==26);
    for(unsigned k=0;k<4;k++){
        for(int f=1;f<=7;f++)for(int d=1;d<=16;d++)for(int a=0;a<=100;a++){
            amb_song_controls_t c={0};c.section[k]=6;
            acid_line_t line={f,d,a,100-a};
            acid_store(&c,k,line);acid_line_t read=acid_read(&c,k);
            assert(!memcmp(&line,&read,sizeof line) && (c.section[k]&7)==6);
        }
    }
    acid_line_t base=acid_current(2);
    assert(base.phrase==2 && base.density==8 && base.accent==24 && !base.slide);
    unsigned count=0;
    for(unsigned i=0;i<16;i++){
        acid_hit_t h=acid_hit(base,i);
        count+=!!h.note;
        if(h.note)assert(!h.slide && (amb_pool()&(1u<<((h.note+12-amb.key)%12))));
    }
    assert(count==8 && acid_hit(base,0).note==58);
    seq_start();amb_render(FS/8);
    turn(EN_K1,1);turn(EN_K2,5);turn(EN_K3,41);turn(EN_K4,76);
    assert(acid_current(2).phrase==2 && acid_part[2].next.phrase==3);
    assert(acid_part[2].next.density==13 && acid_part[2].next.accent==65 && acid_part[2].next.slide==76);
    amb_render(FS*2);assert(acid_current(2).phrase==3 && !acid_part[2].next.phrase);
    turn(EN_K2,-1);turn(EN_K2,1);assert(!acid_part[2].next.phrase);
    seq_stop();amb_render(CTL*3);
    ambr.view=3;ambr.slot=3;amb_save();
    amb_fixture_scene(0);assert(amb_read_slot(3)>0);
    amb_install(&amb_pending);amb_prepare();
    ambr.view=1;ambr.page=4;ambr.target=3;ambr.edit_layer=2;
    assert(acid_active(2) && acid_current(2).phrase==3 && acid_current(2).accent==65 && acid_current(2).slide==76);
    assert(amb_controls.groove[0]==32 && amb_controls.groove[3]==32);
    /* A previous link candidate must never leak into these four controls. */
    ambr.last_edit_route[2]=ROUTE_EQ+1;
    unsigned old=l->lfo_dest,next=amb_next_link[2];
    for(unsigned i=0;i<4;i++)assert(amb_knob_route(2,i)==ROUTE_COUNT);
    fm1_in.buttons|=1u<<panel.btn[B_HOME];press(B_LFO);fm1_in.buttons=0;frame();
    assert(ambr.page==3 && !ambr.last_edit_route[2] && l->lfo_dest==old && amb_next_link[2]==next);
    press(B_SEQ);assert(ambr.page==4 && acid_active(2));
    l->notes[0]=39;press(B_REC);assert(acid_overwrite(2));
    press(B_LFO);press(B_SEQ);assert(!acid_overwrite(2));
    press(B_REC);assert(acid_overwrite(2));fm1_ms+=4100;assert(!acid_overwrite(2));
    press(B_REC);assert(acid_active(2) && l->notes[0]==39 && acid_overwrite(2));
    press(B_REC);assert(!l->generated && l->notes[0]==58 && amb_controls.groove[2]==BONO_GRID);
    assert(!amb_controls.motion[2] && !l->speed && !ambr.recording);
    uint8_t saved[16];memcpy(saved,l->notes,16);assert(l->drums[3]);
    turn(EN_PRESET,-1);assert(acid_active(2));
    flow_point_t p={.phase=FLOW_SPACE};
    acid_chapter(2,&p,3);assert(acid_current(2).density==7);
    p.phase=FLOW_RETURN;acid_chapter(2,&p,3);assert(acid_current(2).density==13);
    assert(!memcmp(saved,l->notes,16));
    /* Moving away discards a pending knob edit. It never changes the seed. */
    seq_start();amb_render(FS/10);turn(EN_K1,1);assert(acid_part[2].next.phrase);
    turn(EN_PRESET,1);assert(!acid_active(2) && !acid_part[2].next.phrase);
    turn(EN_PRESET,-1);assert(acid_active(2) && acid_current(2).phrase==3);
    seq_stop();amb_render(CTL*3);
    ambr.view=0;amb_controls.walk[5]=BONO_GROOVE<<5;
    amb_controls.walk[3]=8;flow.cool[2]=0;
    assert(!(amb_travel_guard()&4));
    flow.now.phase=FLOW_SPACE;flow.stage=1;amb_walk_clock(WALK_BARS,0);flow_apply(1);
    assert(acid_current(2).density==13);
    amb_walk_clock(WALK_BARS,1);
    amb_controls.walk[5]=BONO_SOUNDS<<5;flow.stage=1;flow_apply(1);
    assert(acid_current(2).density==13);
    amb_controls.walk[5]=BONO_GROOVE<<5;
    unsigned lock=amb.layer[3].reserved;amb.layer[3].reserved=0xa4;
    flow.stage=1;flow_apply(1);assert(acid_current(2).density==13);
    amb.layer[3].reserved=lock;flow.stage=1;flow_apply(1);
    assert(acid_current(2).density==7 && acid_read(&amb_controls,2).density==13);
    flow.now.phase=FLOW_PEAK;flow.stage=1;flow_apply(1);
    assert(acid_current(2).density==16 && acid_current(2).accent==100);
    flow.now.phase=FLOW_RETURN;flow.stage=1;flow_apply(1);
    assert(acid_current(2).density==13 && acid_current(2).phrase==3);
    amb_controls.section[2]|=BONO_FOLLOW;
    assert(bono_follows(2) && acid_current(2).density==13);
    /* Full mic object plus all-zero acid tail still needs schema 16.
     * A layer-at-a-time handoff discards pending and live overlays. */
    amb_patch(0,6,0);amb.layer[0].base[P_E0]=AMB_MIC_SOURCE;
    amb_take_start();
    for(unsigned i=0;i<9*AMB_TAKE_FRAMES;i++){
        int16_t s=(int16_t)(14000*sin(i*2.*3.14159265359*220./44100));
        uint32_t frame=(uint16_t)s|((uint32_t)(uint16_t)s<<16);
        amb_take_feed(&frame,1);
    }
    assert(amb_take_finish() && amb_current_take()->length==AMB_TAKE_FRAMES);
    amb_take_t expected=*amb_current_take();
    acid_store(&amb_controls,2,(acid_line_t){7,1,0,0});
    assert(!amb_controls.acid[2]);
    ambr.view=3;ambr.slot=4;amb_save();assert(amb_save_bytes==ST_PAYLOAD_MAX);
    assert(amb_read_slot(4)>0 && amb_load_take && amb_recall_controls()->schema==16);
    acid_part[2].next=acid_part[2].live=acid_open;
    amb_controls.groove[2]=0;recall_mask=11;recall_layers=RECALL_BY_LAYER;amb_recall_layer();
    assert(acid_active(2) && bono_follows(2) && acid_current(2).phrase==7 && !acid_part[2].next.phrase);
    assert(!memcmp(&expected,&amb_pending_song.legacy.take,sizeof expected));
    assert(!memcmp(saved,l->notes,16));
    amb_patch(2,4,1);assert(!acid_active(2) && !amb_controls.groove[2]);
    /* Stock Glass Buoy L2 is twelve turns from Acid. Scale changes
     * affect all seven contours without changing the written pitches. */
    amb_fixture_scene(BONO_GLASS_BUOY);amb_target(2);ambr.view=1;ambr.page=4;ambr.edit_layer=1;
    turn(EN_PRESET,17);assert(bono_source(1)==BONO_ACID && acid_active(1));
    for(unsigned mask=1;mask<4096;mask+=16){
        amb_pool_set(mask);
        for(unsigned f=1;f<=7;f++)for(unsigned i=0;i<16;i++){
            acid_hit_t h=acid_hit((acid_line_t){f,16,0,0},i);
            assert(h.note && (mask&(1u<<((h.note+12-amb.key)%12))));
        }
    }
    /* The two acid voices expose resonance first. Their alternate K2
     * is saved layer density, including the correct HOME+LFO link. */
    for(unsigned i=0;i<2;i++){
        amb_fixture_scene(BONO_GLASS_BUOY);amb_patch(2,i?7:3,i?1:11);
        amb_target(3);ambr.view=0;ambr.edit_layer=2;
        char label[24],value[32];
        amb_knob_value(1,label,value);assert(!strcmp(label,"RES"));
        assert(amb_knob_card(l,1)==H_acid+1 && amb_knob_route(2,1)==ROUTE_MACRO+1);
        unsigned res=l->macro[1];amb_controls.layer_thinning[2]=0;
        turn(EN_K2,2);assert(l->macro[1]==res+4 && !amb_controls.layer_thinning[2]);
        assert(ambr.last_edit_route[2]==ROUTE_MACRO+2);
        fm1_in.buttons|=1u<<panel.btn[B_HOME];frame();
        amb_knob_value(1,label,value);assert(!strcmp(label,"DENSITY"));
        assert(amb_knob_route(2,1)==ROUTE_HOME_DENSITY);
        turn(EN_K2,-3);assert(l->macro[1]==res+4 && amb_controls.layer_thinning[2]==6);
        assert(ambr.last_edit_route[2]==ROUTE_HOME_DENSITY+1);
        fm1_in.buttons=0;frame();
        assert(ambr.target==3 && !ambr.view);
    }
    /* Mid-bar REC captures the playing phrase, including rests,
     * accents and joins, even if the panel previews a denser one. */
    elect(2);turn(EN_K2,5);turn(EN_K3,41);turn(EN_K4,76);
    acid_line_t sounding=acid_current(2);
    seq_start();amb_render(FS/2);turn(EN_K2,3);
    assert(acid_part[2].next.density==16);
    press(B_REC);assert(!l->generated && !acid_part[2].next.phrase);
    for(unsigned i=0;i<16;i++){
        acid_hit_t h=acid_hit(sounding,i);
        assert(l->notes[i]==h.note && l->velocity[i]==h.velocity);
        if(i && l->notes[i] && l->notes[i]!=l->notes[i-1])
            assert(((l->drums[3]>>i)&1)==h.slide);
    }
    puts("PASS Acid phrasing, clock, presets, grid protection, recall and Flow returns.");
}
