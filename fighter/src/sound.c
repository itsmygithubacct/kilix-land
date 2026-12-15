#include "sound.h"
#include "mix.h"

/* Cue identity stays independent of playback. This same bank is used
 * by the real-time sink, display-free tests and offline match captures. */
#define CUE(id,file,vol) {id,0,"audio/" file ".wav",vol,1.f,true}
static const kilix_game_audio_cue_spec bank[]={
    CUE(S_CURSOR,"cursor",.31f), CUE(S_CONFIRM,"confirm",.46f),
    CUE(S_BACK,"back",.33f), CUE(S_START,"start",.88f),
    CUE(S_DASH,"dash",.54f), CUE(S_SWISH,"swish",.43f),
    CUE(S_HIT,"hit",1.f), CUE(S_HEAVY,"heavy",1.23f),
    CUE(S_GUARD,"guard",.78f), CUE(S_PARRY,"parry",.70f),
    CUE(S_BREAK,"break",.84f), CUE(S_LAND,"land",.72f),
    CUE(S_CAST,"cast",.59f), CUE(S_SUPER,"super",.91f),
    CUE(S_KO,"ko",1.08f), CUE(S_VICTORY,"victory",.58f),
    CUE(S_READY,"ready",.53f), CUE(S_TICK,"tick",.24f),
    CUE(S_POWER,"power",.47f),
    CUE(S_COUNT+0,"music-hearthmarket",1.f),
    CUE(S_COUNT+1,"music-nullmarket",1.f),
    CUE(S_COUNT+2,"music-emberlight",1.f),
    CUE(S_COUNT+3,"music-mapleloop",1.f),
    CUE(S_COUNT+KF_MUSIC_MENU,"music-cabinet",1.f)
};

static const kilix_game_music_scene_spec scenes[]={
    {0,S_COUNT+0,0,.72f,true}, {1,S_COUNT+1,0,.72f,true},
    {2,S_COUNT+2,0,.72f,true}, {3,S_COUNT+3,0,.72f,true},
    {KF_MUSIC_MENU,S_COUNT+KF_MUSIC_MENU,0,.74f,true}
};
_Static_assert(sizeof bank/sizeof *bank==KF_CUES,"cue count");

static const kc_bank mix={bank,scenes,S_COUNT,KF_WORLDS+1,S_BACK,S_DASH,S_CAST};

bool kf_sound_init(kilix_game_audio *audio,const char *root,bool offline,
                   char *error,size_t error_size)
{
    return kc_mix_init(audio,&mix,root,offline,error,error_size);
}

void kf_sound_step(kilix_game_audio *audio,const kf_arcade *a)
{
    bool paused=a->screen==BREAK ||
        ((a->screen==OPTIONS || a->screen==GUIDE) && a->previous==BREAK);
    bool fighting=paused || a->screen==ARENA || a->screen==FACEOFF ||
                  a->screen==DEMO || a->screen==RESULTS;
    uint32_t scene=fighting?(uint32_t)a->bout.stage:KF_MUSIC_MENU;
    float music=(float)a->save.setting[MUSIC]*.1f*(paused?.55f:1.f);
    float fx=(float)a->save.setting[EFFECTS]*.1f;
    float pan=(float)(a->bout.p[0].x+a->bout.p[1].x-KF_W*KF_UNIT)/(KF_W*KF_UNIT)*.69f;
    kc_mix_step(audio,&mix,(kc_mix){scene,a->tick,a->sounds,music,fx,pan});
}
