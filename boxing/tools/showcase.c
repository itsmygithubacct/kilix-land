/* Record ordinary game frames and the stereo mix. Skip gaps between
 * highlights, but play the drills and punches at their actual speed. */
#include "draw.h"
#include "record.h"
#include "sound.h"

#include <stdlib.h>

static kf_paint view;
static kilix_game_audio audio;
static kb_game game, bookmark;
static FILE *pcm;
static int frames;

static void capture(void)
{
    kb_draw(&view,&game);
    kb_sound_step(&audio,&game);
    if (!kc_record_frame(&view,&audio,pcm)) {
        perror("showcase");
        exit(1);
    }
    frames++;
}

static void input(unsigned tap)
{
    kb_update(&game,(kf_keys){tap,tap},(kf_keys){0});
}

static void menu(unsigned key,int ticks)
{
    for (int i=0;i<ticks;i++) {
        input(i?0:key);
        capture();
    }
}

static void lesson(void)
{
    menu(0,95);
    menu(DOWN,9);
    menu(DOWN,9);
    menu(DOWN,17);
    menu(OK,70);
    menu(OK,47);
    for (int i=0;i<32;i++) {
        kb_update(&game,(kf_keys){RIGHT,0},(kf_keys){0});
        capture();
    }
    menu(HAND,71);
    menu(HAND,10);
    menu(FOOT,57);
    input(PAUSE);
    input(UP);
    input(OK);
    input(BACK);
    input(UP);
    input(UP);
    input(UP);
}

static unsigned exercise(const kb_gym *d)
{
    const unsigned punch[]={0,HAND,FOOT,ART,DOWN|HAND,UP|ART};
    const unsigned defense[]={GUARD,GUARD|DOWN,DOWN,UP};
    if (d->lesson==HEAVY) return d->tick==24?punch[d->chain[d->cursor]]:0;
    if (d->lesson==DEFENSE) {
        if (d->counter==22) return FOOT;
        int t=d->tick-d->period/2;
        return t>=-9 && t<=0?defense[d->answer]:0;
    }
    if (d->tick!=d->period/2) return 0;
    return d->lesson==ROPE?UP:d->beat%2?FOOT:HAND;
}

static bool camp(void)
{
    menu(OK,45);
    menu(RIGHT,16);
    menu(DOWN,16);
    menu(UP,14);
    menu(LEFT,25);
    menu(OK,57);
    menu(DOWN,15);
    menu(OK,49);
    const int ticks[]={174,144,144,184};
    for (int j=0;j<KB_DRILLS;j++) {
        if (j) input(DOWN);
        input(OK);
        input(OK);
        if (game.screen!=TRAIN || (int)game.lesson!=j) return false;
        for (int t=0;t<KB_DRILL_TICKS;t++) {
            input(exercise(&game.gym));
            if (t<ticks[j]) capture();
        }
        if (game.screen!=EVALUATION || kb_medal(j,game.gym.score)!=3) return false;
        if (j==KB_DRILLS-1) menu(0,76);
        input(BACK);
    }
    menu(BACK,51);
    return game.screen==CAMP && game.save.tour.warmup==3;
}

static void box(void)
{
    kf_keys red=kb_cpu(&game.match,0,2);
    kb_update(&game,red,(kf_keys){0});
}

static bool championship(void)
{
    int shown=0;
    for (int attempt=0;attempt<48 && game.screen==CAMP;attempt++) {
        int leg=game.save.tour.leg;
        input(OK);
        bookmark=game;
        int t=0,impact=0,power=0;
        while (t<24000 && game.screen==ARENA) {
            box();
            if (game.sounds&(1u<<DROP)) impact=t;
            if (game.sounds&(1u<<SIGNATURE)) power=t;
            ++t;
        }
        if (game.screen!=CARD) return false;
        if (game.match.winner!=0) { input(OK); continue; }
        bool won=game.champion;
        if (leg<3 || won) {
            fprintf(stderr,"Roundup %d, arena %d, ticks %d, last drop %d, last power %d, %s\n",
                    leg,game.venue,t,impact,power,kb_result(&game.match));
            int key=leg==1 && power?power:impact?impact:power?power:t-228;
            int begin=leg?kf_clamp(key-151,0,t-1):0;
            int end=leg?key+81:284;
            game=bookmark;
            for (int n=0;n<t;n++) {
                box();
                if ((n>=begin && n<end) || (won && n>=t-155)) capture();
            }
            shown|=1<<game.venue;
        }
        if (won) {
            menu(0,78);
            if (game.replay.count>0) {
                input(BOXES);
                int skip=kf_clamp(game.replay.count-86,0,KB_BEFORE);
                for (int i=0;i<2*skip;i++) input(0);
                menu(0,2*(game.replay.count-skip));
                input(BACK);
            }
            menu(OK,156);
            return game.screen==ENDING && shown==(1<<KF_WORLDS)-1;
        }
        input(OK);
    }
    return false;
}

int main(int argc,char **argv)
{
    if (argc!=2) return 2;
    char error[256]={0};
    if (!kb_paint_init(&view,"assets/boxing") ||
        !kb_sound_init(&audio,"assets/boxing",true,error,sizeof error)) {
        fprintf(stderr,"showcase: could not load game assets %s\n",error);
        return 1;
    }
    pcm=fopen(argv[1],"wb");
    if (!pcm) { perror(argv[1]); return 1; }
    kb_init(&game,820);
    lesson();
    bool complete=camp() && championship();
    kilix_game_audio_shutdown(&audio);
    kf_paint_free(&view);
    fprintf(stderr,"Captured %d frames from Kilix Boxing\n",frames);
    return fclose(pcm) || fflush(stdout) || !complete;
}
