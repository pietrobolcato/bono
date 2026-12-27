/* SPDX-License-Identifier: GPL-3.0-only */
#define BONO_HARNESS_ONLY 1
#define AMB_MAIN unused_bono_main
#define AMB_TEST_PRODUCTION_LIBRARY
#include "amb_native_test.c"

int main(int argc,char **argv)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();
    fm6_init();
    /* Optional image written by an unmodified 0.4 host build from its first
     * eight arrangements, master 500..507. Scan without touching originals. */
    if(argc==2){
        FILE *f=fopen(argv[1],"rb");assert(f);
        assert(fread(amb_nor,1,sizeof amb_nor,f)==sizeof amb_nor);fclose(f);
        unsigned before=amb_writes;
        uint32_t original=st_crc32(amb_nor,0xa8000);
        amb_scan_slots();
        for(unsigned i=0;i<8;i++){
            assert(amb_slot_state[i]==AMB_SAVED && !amb_tags[i].ch[0] && !amb_tags[i].icon);
            assert(amb_recall(i) && amb.master==500+i);
        }
        assert(amb_writes==before);
        amb_slot_edit(31);amb_save();assert(amb_slot_state[31]==AMB_SAVED);
        assert(st_crc32(amb_nor,0xa8000)==original);
        memset(amb_nor,255,sizeof amb_nor);amb_scan_slots();
    }
    amb_fixture_scene(0);ambr.view=0;
    assert(AMB_SLOTS==32 && amb_object(32)==OBJ_COUNT);
    press(B_SAVE);turn(EN_SELECT,-1);assert(ambr.slot==31);
    turn(EN_SELECT,1);assert(!ambr.slot);
    for(unsigned i=0;i<AMB_SLOTS;i++){
        uint32_t obj=amb_object(i),off=i<4?0x97000+i*8192:0xa0000+(i-4)*8192;
        assert(obj==(i<4?1+i:11+i-4));
        assert(st_sector(obj,0)==off && st_sector(obj,1)==off+4096);
        assert(ambr.slot==i && amb_slot_state[i]==AMB_EMPTY);
        amb.master=500+i;amb_controls.walk[4]=i%4;
        press(B_REC);assert(amb_slot_state[i]==AMB_SAVED);
        turn(EN_SELECT,1);
    }
    /* Rescan from flash and browse through the boundary between banks. */
    memset(amb_slot_state,0,sizeof amb_slot_state);amb_scan_slots();
    unsigned prev=0;
    for(unsigned i=AMB_SLOTS;i-->0;){
        prev=amb_next_piece(prev,-1);assert(prev==AMB_SCENE_COUNT+i);
        assert(amb_recall(i) && amb.master==500+i && amb_controls.walk[4]==i%4);
    }
    press(B_HOME);press(B_SAVE);turn(EN_SELECT,-1);
    unsigned before=amb_writes;
    amb.master=800;press(B_REC);assert(ambr.overwrite && amb_writes==before);
    turn(EN_SELECT,-1);assert(!ambr.overwrite);
    turn(EN_SELECT,1);press(B_REC);press(B_HOME);
    assert(amb_writes==before && amb_recall(31) && amb.master==531);
    /* Commit slot 32 only after STOP. A later interrupted write keeps it. */
    press(B_SAVE);turn(EN_SELECT,-1);song.playing=1;amb.master=805;
    press(B_REC);press(B_REC);assert(amb_save_slot==32 && amb_writes==before);
    turn(EN_SELECT,1);amb.master=901;song.playing=0;amb_input();
    assert(!amb_save_slot && amb_writes==before+1 && amb_recall(31) && amb.master==805);
    ambr.slot=31;ambr.overwrite=1;amb_flash_fail=2;amb.master=909;
    amb_save();amb_flash_fail=-1;
    assert(amb_recall(31) && amb.master==805);
    for(unsigned i=0;i<31;i++)assert(amb_recall(i) && amb.master==500+i);
    /* A slot label belongs to the same A/B copy as its music. */
    press(B_HOME);press(B_SAVE);
    assert(!ambr.slot && !amb_draft.icon && !amb_draft.ch[0]);
    assert(amb_help_pages(NULL)==5);
    amb_knob(1,4);amb_knob(0,1);amb_knob(1,2);amb_knob(2,3);
    assert(amb_draft.ch[0]==4 && amb_draft.ch[1]==2 && amb_draft.icon==3);
    press(B_REC);assert(ambr.overwrite);
    press(B_HOME);press(B_SAVE);assert(!amb_draft.icon && !amb_draft.ch[0]);
    amb_knob(1,4);amb_knob(0,-1);amb_knob(1,-1);amb_knob(2,-1);
    amb_tag_t label=amb_draft;
    assert(label.icon==48 && label.ch[6]);
    press(B_REC);press(B_REC);
    memset(amb_tags,0,sizeof amb_tags);amb_scan_slots();
    assert(!memcmp(&amb_tags[0],&label,sizeof label));
    press(B_HOME);press(B_SAVE);assert(!memcmp(&amb_draft,&label,sizeof label));
    /* Edits after arming need a new confirmation. */
    press(B_REC);amb_knob(1,1);assert(!ambr.overwrite);
    song.playing=1;press(B_REC);press(B_REC);assert(amb_save_slot==1);
    amb_tag_t captured=amb_draft;
    turn(EN_SELECT,1);amb_knob(2,4);
    assert(!memcmp(&amb_tags[0],&label,sizeof label));
    song.playing=0;amb_input();amb_scan_slots();
    assert(!memcmp(&amb_tags[0],&captured,sizeof captured) && !amb_tags[1].icon);
    turn(EN_SELECT,-1);amb_knob(1,2);amb_flash_fail=2;press(B_REC);press(B_REC);
    amb_flash_fail=-1;amb_scan_slots();assert(!memcmp(&amb_tags[0],&captured,sizeof captured));
    st_hdr_t h;assert(st_current(amb_object(0),&h)>=0);
    /* Label-only updates must never substitute the currently playing song.
     * Switch destinations while queued, then power up with the original payload. */
    static unsigned char original[ST_PAYLOAD_MAX],check[ST_PAYLOAD_MAX];
    int n=st_load(amb_object(0),original,sizeof original);assert(n>0);
    press(B_HOME);press(B_SAVE);assert(amb_help_pages(NULL)==5);
    amb.master=999;amb_knob(3,1);amb_knob(1,2);amb_knob(2,1);
    amb_tag_t renamed=amb_draft;
    song.playing=1;before=amb_writes;press(B_REC);
    assert(amb_save_slot==1 && !ambr.overwrite && amb_writes==before);
    turn(EN_SELECT,1);press(B_HOME);song.playing=0;amb_input();
    assert(!amb_save_slot && amb_writes==before+1);
    assert(st_load(amb_object(0),check,sizeof check)==n && !memcmp(check,original,n));
    amb_scan_slots();assert(!memcmp(&amb_tags[0],&renamed,sizeof renamed));
    press(B_SAVE);amb_knob(3,1);amb_knob(2,3);amb_flash_fail=2;press(B_REC);
    amb_flash_fail=-1;amb_scan_slots();
    assert(!memcmp(&amb_tags[0],&renamed,sizeof renamed));
    assert(st_load(amb_object(0),check,sizeof check)==n && !memcmp(check,original,n));
    /* Raw eight-byte labels from the initial build. Each of the original
     * IDs must keep its name, its icon and the exact musical payload. */
    static const char *old_names[]={"Off","PAD","DRONE","BELLS","BASS","DRUMS","TEXTURE","SAMPLE","LEAD"};
    uint8_t raw[8]={1,2,3,4,5,6,37,0};
    char key[16],value[24];
    for(unsigned id=0;id<NELEM(old_names);id++){
        raw[7]=id;
        assert(!st_save_tag(amb_object(0),original,n,-1,raw));
        assert(amb_read_slot(0)>0);
        amb_slot_edit(0);amb_knob_value(2,key,value);
        assert(!memcmp(&amb_draft,raw,sizeof raw) && !strcmp(value,old_names[id]));
    }
    /* Every new label survives Name only, storage and recall. An unknown
     * icon from another build must leave valid characters intact. */
    raw[7]=49;
    assert(!st_save_tag(amb_object(0),original,n,-1,raw));
    assert(amb_read_slot(0)>0 && !amb_tags[0].icon && !memcmp(&amb_tags[0],raw,7));
    amb_slot_edit(0);
    amb_knob(3,1);
    for(unsigned id=1;id<=48;id++){
        amb_knob(2,1);amb_knob_value(2,key,value);raw[7]=id;
        assert(!strcmp(key,"ICON") && *value && strlen(value)<=7 && strcmp(value,"Off"));
        assert(!memcmp(&amb_draft,raw,sizeof raw));
        press(B_REC);
        assert(!ambr.overwrite && !amb_save_slot);
        assert(st_load_tag(amb_object(0),check,sizeof check,&label)==n);
        assert(!memcmp(check,original,n) && !memcmp(&label,raw,sizeof raw));
        assert(amb_recall(0) && !memcmp(&amb_tags[0],raw,sizeof raw));
    }
    amb_knob(2,1);assert(!amb_draft.icon);
    /* Pre-label headers and generic writes have all reserved bytes erased. */
    assert(!st_save(amb_object(0),original,n));
    amb_scan_slots();assert(!amb_tags[0].icon && !amb_tags[0].ch[0]);
    /* Foreign records get a warning even in the last pair. Merely opening
     * them must never rewrite them. HOME cancels an armed replacement. */
    uint8_t foreign[13]={0x11,0x22};
    assert(!st_save(amb_object(31),foreign,sizeof foreign));
    amb_scan_slots();assert(amb_slot_state[31]==AMB_UNREADABLE);
    assert(amb_next_piece(0,-1)==AMB_SCENE_COUNT+30);
    press(B_HOME);press(B_SAVE);turn(EN_SELECT,-1);
    before=amb_writes;press(B_REC);assert(ambr.overwrite);press(B_HOME);
    assert(amb_writes==before && st_load(amb_object(31),check,sizeof check)==sizeof foreign);
    assert(!memcmp(foreign,check,sizeof foreign));
    assert(amb_read_slot(32)<0 && amb_read_slot(255)<0);
    puts("32 songs: sector pairs, IDs, browse, cancel, stop-time write and recovery PASS");
    return 0;
}
