#include "sound.h"
#include "mix.h"

#define CUE(id,file,gain) {id,0,"audio/" file ".wav",gain,1.f,true}
static const kilix_game_audio_cue_spec bank[]={
    CUE(SELECT,"select",.34f), CUE(CONFIRM,"confirm",.52f), CUE(CANCEL,"cancel",.4f),
    CUE(ROUND_BELL,"bell",.65f), CUE(SWISH,"swish",.48f), CUE(LIGHT_HIT,"jab",.83f),
    CUE(HEAVY_HIT,"hook",.99f), CUE(BODY_HIT,"body",.95f), CUE(CAUGHT,"glove",.66f),
    CUE(PARRY,"parry",.53f), CUE(DODGE,"slip",.54f), CUE(CRACK,"crack",.75f),
    CUE(SIGNATURE,"signature",.77f), CUE(DROP,"drop",.97f), CUE(STEP_IN,"step",.4f),
    CUE(BAG_HIT,"bag",.78f), CUE(REBOUND,"rebound",.66f), CUE(SKIP,"rope",.59f),
    CUE(MISS_BEAT,"miss",.38f), CUE(GOOD_BEAT,"good",.5f), CUE(COUNT_BEAT,"count",.78f),
    CUE(STAND_UP,"rise",.54f), CUE(FULL,"full",.48f), CUE(TEN_LEFT,"ten",.45f),
    CUE(TRIPLE_BELL,"triple",.66f), CUE(CROWD,"crowd",.51f), CUE(VICTORY,"win",.6f),
    CUE(NEW_BEST,"record",.67f),
    CUE(KB_EFFECTS+0,"music-switchyard",1.f), CUE(KB_EFFECTS+1,"music-pier",1.f),
    CUE(KB_EFFECTS+2,"music-sunspire",1.f), CUE(KB_EFFECTS+3,"music-orbit",1.f),
    CUE(KB_EFFECTS+4,"music-walkout",1.f)
};
static const kilix_game_music_scene_spec scenes[]={
    {0,KB_EFFECTS+0,0,.57f,true},{1,KB_EFFECTS+1,0,.57f,true},
    {2,KB_EFFECTS+2,0,.57f,true},{3,KB_EFFECTS+3,0,.57f,true},
    {4,KB_EFFECTS+4,0,.69f,true}
};
_Static_assert(sizeof bank/sizeof *bank==KB_EFFECTS+KF_WORLDS+1,"cue count");
static const kc_bank mix={bank,scenes,KB_EFFECTS,KF_WORLDS+1,CANCEL,SWISH,STEP_IN};

bool kb_sound_init(kilix_game_audio *a,const char *root,bool offline,
                   char *error,size_t error_size)
{
    if (!kc_mix_init(a,&mix,root,offline,error,error_size)) return false;
    kilix_game_audio_set_bus(a,KILIX_GAME_AUDIO_BUS_MASTER,.8f);
    return true;
}

void kb_sound_step(kilix_game_audio *a,const kb_game *g)
{
    kb_screen s=g->screen==GUIDE?g->guide_from:g->screen;
    bool paused=s==PAUSED;
    if (paused) s=g->paused_from;
    bool fight=s==ARENA || s==REPLAY || s==CARD || s==CAMP;
    bool gym=s==GYM || s==TRAIN || s==EVALUATION;
    unsigned scene=fight?(unsigned)g->venue:gym?0u:KF_WORLDS;
    bool quiet=paused || s==REPLAY || s==TRAIN || (fight && g->match.phase==COUNTING);
    float music=(float)g->save.setting[MUSIC]*(quiet?.048f:.1f);
    float fx=(float)g->save.setting[EFFECTS]*.1f;
    const kb_match *m=kb_view(g);
    float pan=fight?(float)(m->p[0].x+m->p[1].x-KF_W)/1300.f:0.f;
    kc_mix_step(a,&mix,(kc_mix){scene,g->tick,g->sounds,music,fx,pan});
}
