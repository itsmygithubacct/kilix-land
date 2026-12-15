#include "sound.h"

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

bool kf_sound_init(kilix_game_audio *audio,const char *root,bool offline,
                   char *error,size_t error_size)
{
    kilix_game_audio_options opts;
    kilix_game_audio_options_init(&opts);
    opts.cue_count=KF_CUES;
    opts.data.local_root=root;
    opts.cues=bank;
    opts.cue_spec_count=KF_CUES;
    opts.scenes=scenes;
    opts.scene_count=KF_WORLDS+1;
    opts.mixer.offline=offline;
    opts.mixer.output_channels=2;
    opts.require_mixer=offline;
    return kilix_game_audio_init(audio,&opts,error,error_size);
}

void kf_sound_step(kilix_game_audio *audio,const kf_arcade *a)
{
    if (!kilix_game_audio_is_ready(audio)) return;
    bool paused=a->screen==BREAK ||
        ((a->screen==OPTIONS || a->screen==GUIDE) && a->previous==BREAK);
    bool fighting=paused || a->screen==ARENA || a->screen==FACEOFF ||
                  a->screen==DEMO || a->screen==RESULTS;
    uint32_t scene=fighting?(uint32_t)a->bout.stage:KF_MUSIC_MENU;
    float music=(float)a->save.setting[MUSIC]*.1f*(paused?.55f:1.f);
    float fx=(float)a->save.setting[EFFECTS]*.1f;
    if (kilix_game_audio_bus_gain(audio,KILIX_GAME_AUDIO_BUS_MUSIC)!=music)
        kilix_game_audio_set_bus(audio,KILIX_GAME_AUDIO_BUS_MUSIC,music);
    kilix_game_audio_set_bus(audio,KILIX_GAME_AUDIO_BUS_SFX,fx);
    kilix_game_audio_set_bus(audio,KILIX_GAME_AUDIO_BUS_UI,fx);
    if (audio->current_scene!=scene) (void)kilix_game_audio_set_scene(audio,scene);
    for (unsigned j=0;j<S_COUNT;++j) {
        if (!(a->sounds & (1u<<j))) continue;
        kilix_game_audio_bus bus=j<=S_BACK?KILIX_GAME_AUDIO_BUS_UI:KILIX_GAME_AUDIO_BUS_SFX;
        float pan=0.f,pitch=1.f;
        if (j>=S_DASH && j<=S_CAST) {
            const kf_bout *b=&a->bout;
            pan=(float)(b->p[0].x+b->p[1].x-KF_W*KF_UNIT)/(KF_W*KF_UNIT)*.69f;
            pitch=.95f+(float)(a->tick%11u)*.01f;
        }
        if (fx>0) (void)kilix_game_audio_play_pan(audio,j,bus,1.f,pitch,pan);
    }
    kilix_game_audio_update(audio,1.f/(float)KF_HZ);
}
