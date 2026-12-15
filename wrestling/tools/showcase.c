/* A highlights reel of real runs. The only inputs are menu key presses
 * and the same CPU controllers as the attract mode. Each cut plays at
 * normal speed. Keep the deciding fall and title ceremony uninterrupted. */
#include "draw.h"
#include "record.h"
#include "sound.h"

#include <stdlib.h>

static kf_paint view;
static kilix_game_audio audio;
static kw_game game;
static FILE *pcm;
static int frames;

static void capture(void)
{
    kw_draw(&view,&game);
    kw_sound_step(&audio,&game);
    if (!kc_record_frame(&view,&audio,pcm)) {
        perror("showcase");
        exit(1);
    }
    ++frames;
}

static void menu(unsigned key,int ticks)
{
    for (int i=0;i<ticks;++i) {
        unsigned edge=i?0:key;
        kw_step(&game,(kf_keys[2]){{edge,edge},{0}});
        capture();
    }
}

static void wrestle(kw_game *g)
{
    bool tour=g->mode==TOUR;
    kf_keys inputs[2]={kw_cpu(&g->match,0,tour?2:1),{0}};
    if (!tour) inputs[1]=kw_cpu(&g->match,1,1);
    kw_step(g,inputs);
}

static void cut(uint32_t seed,int a,int b,int skip,int length)
{
    kw_init(&game,seed);
    kw_start(&game,LOCAL,a,b,a/KF_CREW);
    kw_step(&game,(kf_keys[2]){{OK,OK},{0}});
    for (int i=0;i<skip+length && game.screen==RING;++i) {
        wrestle(&game);
        if (i>=skip) capture();
    }
}

static bool championship(void)
{
    kw_init(&game,405);
    kw_start(&game,TOUR,0,0,0);
    for (int bout=0;bout<20;++bout) {
        kw_step(&game,(kf_keys[2]){{OK,OK},{0}});
        if (game.run.leg==TOUR_STOPS-1) {
            kw_game finish=game;
            int total=0;
            while (total<9000 && finish.screen==RING) { wrestle(&finish); ++total; }
            if (finish.screen==RESULT && kw_champion(&finish)) {
                for (int i=0;i<total;++i) {
                    wrestle(&game);
                    if (i>=total-492) capture();
                }
                menu(0,165);
                return kw_champion(&game);
            }
        }
        for (int i=0;i<9000 && game.screen==RING;++i) wrestle(&game);
        if (game.screen!=RESULT) return false;
        kw_step(&game,(kf_keys[2]){{OK,OK},{0}});
    }
    return false;
}

int main(int argc,char **argv)
{
    if (argc!=2) return 2;
    char error[256]={0};
    if (!kw_paint_init(&view,"assets/wrestling","assets/fighter") ||
        !kw_sound_init(&audio,"assets/wrestling",true,error,sizeof error)) {
        fprintf(stderr,"showcase: could not load game assets %s\n",error);
        return 1;
    }
    pcm=fopen(argv[1],"wb");
    if (!pcm) { perror(argv[1]); return 1; }

    kw_init(&game,573);
    menu(0,103);
    menu(DOWN,13);
    menu(DOWN,18);
    menu(OK,51);
    menu(OK,39);
    menu(OK,48);
    menu(OK,80);
    menu(OK,1);
    for (int i=0;i<413;++i) { wrestle(&game); capture(); }

    cut(189,5,9,111,315);   /* Grid Dome, reversal and power bomb */
    cut(264,11,14,899,322); /* Sky Spire, corner splash */
    cut(98,15,19,1111,345); /* Moon Bowl, submission */
    bool won=championship();
    kilix_game_audio_shutdown(&audio);
    kf_paint_free(&view);
    fprintf(stderr,"Captured %d frames of game and mixer output\n",frames);
    return fclose(pcm) || fflush(stdout) || !won;
}
