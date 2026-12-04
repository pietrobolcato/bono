/* Dump the five original factory recordings before packing the Bono bank. */
#define BONO_SOURCE_BANK 1
#define BONO_HARNESS_ONLY 1
#define AMB_TEST_PRODUCTION_LIBRARY 1
#include "amb_native_test.c"
int main(int argc,char **argv)
{
    if(argc!=2)return 1;
    amb_sample_seek_init();
    for(unsigned src=2;src<=6;src++){
        char name[512];snprintf(name,sizeof name,"%s/%u.pcm",argv[1],src);
        FILE *f=fopen(name,"wb");if(!f)return 1;
        for(unsigned i=0;i<amb_recordings[src].length;i++){
            int16_t sample=amb_recorded_at(0,src,amb_recordings[src].pcm,i);
            fwrite(&sample,sizeof sample,1,f);
        }
        fclose(f);
    }
    return 0;
}
