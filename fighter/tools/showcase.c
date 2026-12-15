/* Capture the real menus and seeded local matches at one image and
 * exactly 735 stereo samples per tick. No terminal or sound sink. */
#include "paint.h"
#include "sound.h"

#include <stdio.h>
#include <stdlib.h>

enum { SAMPLES=44100/KF_HZ, CUT=260, LIMIT=KF_HZ*360 };
_Static_assert(SAMPLES*KF_HZ==44100,"integer audio frames");

static kf_paint view;
static kilix_game_audio audio;
static kf_arcade game;
static FILE *pcm;
static int frames;

static void capture(void)
{
    static uint8_t pixels[KF_W*KF_H*4];
    int16_t sample[2*SAMPLES];
    uint8_t bytes[4*SAMPLES];
    kf_draw(&view,&game);
    kf_sound_step(&audio,&game);
    pcmmix_mix_block(&audio.mixer,sample,SAMPLES);
    for(int i=0;i<2*SAMPLES;++i) {
        bytes[i*2]=(uint8_t)sample[i];
        bytes[i*2+1]=(uint8_t)((uint16_t)sample[i]>>8);
    }
    if (!sr_pack_rgba(&view.canvas,pixels,sizeof pixels) ||
        fwrite(pixels,1,sizeof pixels,stdout)!=sizeof pixels ||
        fwrite(bytes,1,sizeof bytes,pcm)!=sizeof bytes) {
        perror("showcase");
        exit(1);
    }
    ++frames;
}

static void menu(unsigned key,int duration)
{
    for(int i=0;i<duration;++i) {
        unsigned edge=i?0:key;
        kf_step(&game,(kf_keys[2]){{edge,edge},{0}});
        capture();
    }
}

static void fight(kf_arcade *a)
{
    kf_keys input[2];
    for(int i=0;i<2;++i) input[i]=kf_cpu_input(&a->bout,i,2);
    kf_step(a,input);
}

/* Find an uninterrupted passage with lots of action. For the last
 * stage, take the finish of the deciding round and the result screen. */
static int start_of_cut(kf_arcade a,bool finale)
{
    int weight[CUT]={0};
    int top=-1,begin=0,active=0,sum=0;
    for(int i=0;i<LIMIT && a.screen==ARENA;++i) {
        fight(&a);
        if (a.screen==RESULTS && finale) return i-CUT-70;
        active=a.bout.phase==LIVE ? active+1 : 0;
        int value=(a.sounds&(1u<<S_HIT) ? 3 : 0)+(a.sounds&(1u<<S_HEAVY) ? 4 : 0)
                +(a.sounds&(1u<<S_SUPER) ? 9 : 0)+(a.sounds&(1u<<S_PARRY) ? 4 : 0)
                +(a.sounds&(1u<<S_DASH) ? 1 : 0)+(a.sounds&(1u<<S_CAST) ? 2 : 0);
        sum+=value-weight[i%CUT];
        weight[i%CUT]=value;
        if (active>CUT && sum>top) {
            top=sum;
            begin=i-CUT+1;
        }
    }
    return begin;
}

int main(int argc,char **argv)
{
    if (argc!=2) return 2;
    char error[256]={0};
    if (!kf_paint_init(&view,"assets/fighter") ||
        !kf_sound_init(&audio,"assets/fighter",true,error,sizeof error)) {
        fprintf(stderr,"showcase: could not load game assets %s\n",error);
        return 1;
    }
    pcm=fopen(argv[1],"wb");
    if (!pcm) { perror(argv[1]); return 1; }
    kf_init(&game,KF_DEFAULT_SEED);
    menu(0,90);
    menu(DOWN,12);
    menu(DOWN,23);
    menu(OK,48);
    menu(OK,21);
    menu(UP,10);
    menu(LEFT,40);
    menu(OK,40);
    menu(OK,69);
    menu(OK,1);
    for(int i=0;i<KF_INTRO+CUT;++i) { fight(&game); capture(); }
    for(int stage=1;stage<KF_WORLDS;++stage) {
        bool finale=stage==KF_WORLDS-1;
        kf_start(&game,LOCAL,stage*KF_CREW,stage*KF_CREW+4,stage);
        kf_step(&game,(kf_keys[2]){{OK,OK},{0}});
        int skip=start_of_cut(game,finale);
        for(int i=0;i<skip;++i) fight(&game);
        for(int i=0;i<CUT+(finale?169:0);++i) { fight(&game); capture(); }
    }
    kilix_game_audio_shutdown(&audio);
    kf_paint_free(&view);
    fprintf(stderr,"Captured %d frames of game and mixer output\n",frames);
    return fclose(pcm) || fflush(stdout) || game.screen!=RESULTS;
}
