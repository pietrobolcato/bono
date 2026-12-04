/* SPDX-License-Identifier: GPL-3.0-only */
/* Native Bono playback with the same EDIT / SOUND picker as the front panel.
 * Usage: palette-audition FAMILY CHOICE solo|mix|auto OUTPUT.wav */
#define BONO_HARNESS_ONLY 1
#define AMB_MAIN unused_amb_main
#define AMB_TEST_PRODUCTION_LIBRARY 1
#include "amb_native_test.c"

static const unsigned ids[][4]={{BONO_CELLAR_KIT,BONO_GHOST_KIT,0,BONO_SPARSE_TICKS},{0,20,21},{30,31,32,33},{18,34}};
enum { TONO_FAVOURITES=4 };
static const unsigned favourite_ids[]={19,0,1,7,2};
static const unsigned counts[]={4,3,4,2,NELEM(favourite_ids)};

static void choose(unsigned k,unsigned patch)
{
    amb_layer_t *l=&amb.layer[k];
    ambr.view=1;ambr.page=1;ambr.edit_layer=k;ambr.bank=0;ambr.proposal=255;
    unsigned pos=amb_sound_to_browser(l->role,patch);
    assert(amb_sound_from_browser(l->role,pos)==patch);
    unsigned current=amb_sound_to_browser(l->role,l->patch);
    if(current!=pos){amb_browse_proposal((int)pos-(int)current);amb_rec();}
    else amb_patch(k,l->role,patch);
    assert(l->patch==patch);
    l->base[P_TRANS]=0; /* Compare every bass at the score's written register. */
    l->base[P_PAN]=(int[]){0,0,-8,12}[k];
    l->level=(unsigned[]){80,82,102,65}[k];
}

static void setup(unsigned family,unsigned choice)
{
    memset(amb_nor,255,sizeof amb_nor);ui_power_on();amb_init();fm6_init();amb_fixture_scene(3);
    amb.global[G_BPM]=124;amb_controls.walk[0]=WALK_OFF;
    for(unsigned k=0;k<4;k++)choose(k,ids[k][k==family?choice:0]);
    if(family==TONO_FAVOURITES){
        /* Keep the other three layers and the written pitch, slides and velocity
         * identical so the two acid engines can be compared directly. */
        static const uint8_t melody[]={54,0,54,57,0,61,0,52,54,66,0,61,0,57,52,0};
        unsigned role=choice==0?3:7;
        amb_patch(2,role,0);choose(2,favourite_ids[choice]);
        amb_layer_t *l=&amb.layer[2];
        l->generated=0;l->speed=0;
        amb_controls.groove[2]=BONO_GRID;
        memcpy(l->notes,melody,sizeof melody);
        for(unsigned step=0;step<16;step++)l->velocity[step]=step%4?76:104;
        memset(l->drums,0,sizeof l->drums);l->drums[3]=(1u<<2)|(1u<<8);
    }
    ambr.view=0;ambr.page=0;ambr.target=0;
    for(unsigned i=0;i<32;i++)amb_prepare();
    amb_render(FS/2);
    assert(amb_valid(&amb));
}

static void strike(unsigned k,unsigned step)
{
    static const unsigned kit[]={36,37,38,42,46,36,38,42};
    unsigned sub[]={42,42,49,40,42,45,38,42};
    if(k==0){
        if(!(step%4))trk_note_on(&trk[k],kit[(step/4)%8],94);
    }else if(k==1){
        if(!(step%4))trk_note_on(&trk[k],sub[(step/4)%8],95);
        if(step%4==2)trk_all_off(&trk[k]);
    }else if(k==2){
        if(step%8==2 || step%8==5){
            trk_note_on(&trk[k],57,84);trk_note_on(&trk[k],64,81);
        }else if(step%8==3 || step%8==6)trk_all_off(&trk[k]);
    }else if(step==0 || step==32){
        trk_note_on(&trk[k],57,76);trk_note_on(&trk[k],64,70);
    }else if(step==24 || step==52)trk_all_off(&trk[k]);
}

int main(int argc,char **argv)
{
    if(argc!=5)return 2;
    unsigned family=atoi(argv[1]),choice=atoi(argv[2]);
    if(family>=NELEM(counts) || choice>=counts[family])return 2;
    int solo=!strcmp(argv[3],"solo"),auto_run=!strcmp(argv[3],"auto");
    if(!solo && !auto_run && strcmp(argv[3],"mix"))return 2;
    setup(family,choice);
    int solo_keys=solo && family!=TONO_FAVOURITES;
    if(!solo_keys){
        if(solo)ensemble_stop_mask=15^(1u<<2);
        if(auto_run){amb_controls.walk[0]=WALK_BARS;amb_controls.walk[1]=amb_controls.walk[2]=2;amb_controls.walk[3]=4;}
        seq_start();
    }
    unsigned bar=(FS*240u+62)/124, skip=solo_keys || auto_run?0:4*bar;
    unsigned frames=(auto_run?20:4)*bar, written=0,previous=~0u;
    int pos=0;
    FILE *f=fopen(argv[4],"wb");if(!f)return 1;
    wav_hdr(f,frames);
    for(unsigned at=0;written<frames;at+=CTL){
        unsigned step=(uint64_t)at*124*4/(60u*FS);
        if(solo_keys && step!=previous)strike(family,step);
        if(auto_run && step!=previous){amb_auto_tick();if(pos!=bono_mix.position){pos=bono_mix.position;fprintf(stderr,"%.2fs %d\n",(double)at/FS,pos);}}
        previous=step;
        int32_t out[2*CTL];mix_block(out,CTL);amb_output(out,CTL);
        for(unsigned i=0;i<CTL && written<frames;i++)if(at+i>=skip){wav_put(f,out[2*i],out[2*i+1]);written++;}
    }
    return fclose(f)!=0;
}
