/* SPDX-License-Identifier: GPL-3.0-only */
/* All Bono VOICE recipes and variations must remain wordless. Run once with
 * -DFELUCCA_WORDS=1 and once without, passing an output file to compare PCM. */
#define BONO_TEST_MAIN bono_suite
#include "bono_test.c"

int main(int argc,char **argv)
{
    FILE *pcm=argc>1?fopen(argv[1],"wb"):NULL;
    assert(argc==1 || pcm);
    memset(amb_nor,255,sizeof amb_nor);
    ui_power_on();amb_init();fm6_init();
    assert(TP[P_VLANG].def==0);
    for(unsigned i=0;i<NELEM(amb_route_param);i++)assert(amb_route_param[i]!=P_VLANG);
    for(unsigned s=0;s<AMB_SCENE_COUNT;s++){
        amb_fixture_scene(s);
        for(unsigned k=0;k<4;k++)
            assert(amb.layer[k].engine!=ENGI_VOICE || !amb.layer[k].base[P_VLANG]);
    }
    amb_fixture_scene(4);amb_target(1);
    unsigned recipes=0,voicings=0;
    for(unsigned r=0;r<NELEM(AMB_ROLE);r++){
        if(r==6)continue; /* sampled audio */
        for(unsigned p=0;p<amb_patch_count(r);p++){
            const amb_recipe_t *a=amb_recipe(r,p);
            if(a->engine!=ENGI_VOICE)continue;
            assert(!ENG_FORMANT.presets[a->preset].xp);
            recipes++;
            amb_patch(0,r,p);
            unsigned n=amb_variation_count(&amb.layer[0]);
            for(unsigned i=0;i<(n?n:1);i++){
                amb_patch(0,r,p);
                if(n)amb_apply_variation(0,i);
                assert(!amb.layer[0].base[P_VLANG]);
                for(unsigned j=0;j<32;j++)amb_prepare();
                amb_render(FS/4);
                assert(trk[0].engine==ENGI_VOICE && !trk[0].p[P_VLANG]);
                trk_note_on(&trk[0],60,100);
                unsigned audible=0;
                for(unsigned frame=0;frame<FS;frame+=CTL){
                    if(frame==FS/2/CTL*CTL)trk_note_off(&trk[0],60);
                    int32_t out[2*CTL];mix_block(out,CTL);amb_output(out,CTL);
                    if(pcm)assert(fwrite(out,sizeof out,1,pcm)==1);
                    for(unsigned x=0;x<2*CTL;x++)audible+=out[x]!=0;
                }
                assert(audible>1000);
                trk_all_off(&trk[0]);voicings++;
            }
        }
    }
    if(pcm)assert(!fclose(pcm));
    assert(recipes && voicings);
    printf("VOICE %u recipes, %u voicings PASS\n",recipes,voicings);
    return 0;
}
