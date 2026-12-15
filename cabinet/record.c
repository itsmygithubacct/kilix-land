#include "record.h"

enum { SAMPLES=44100/KF_HZ };
_Static_assert(SAMPLES*KF_HZ==44100,"integer audio frames");

bool kc_record_frame(const kf_paint *v,kilix_game_audio *audio,FILE *pcm)
{
    static uint8_t pixels[KF_W*KF_H*4];
    int16_t samples[2*SAMPLES];
    uint8_t bytes[4*SAMPLES];
    pcmmix_mix_block(&audio->mixer,samples,SAMPLES);
    for (int i=0;i<2*SAMPLES;++i) {
        bytes[i*2]=(uint8_t)samples[i];
        bytes[i*2+1]=(uint8_t)((uint16_t)samples[i]>>8);
    }
    return sr_pack_rgba(&v->canvas,pixels,sizeof pixels) &&
           fwrite(pixels,1,sizeof pixels,stdout)==sizeof pixels &&
           fwrite(bytes,1,sizeof bytes,pcm)==sizeof bytes;
}
