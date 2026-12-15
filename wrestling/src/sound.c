#include "sound.h"
#include "mix.h"

#define CUE(id,file,gain) {id,0,"audio/" file ".wav",gain,1.f,true}
static const kilix_game_audio_cue_spec bank[]={
    CUE(NAV,"nav",.30f), CUE(ACCEPT,"accept",.51f), CUE(CANCEL,"cancel",.37f),
    CUE(BELL,"bell",.73f), CUE(CROWD,"crowd",.62f), CUE(STEP_IN,"step",.49f),
    CUE(WHOOSH,"whoosh",.59f), CUE(SMACK,"smack",.95f), CUE(THUD,"thud",1.13f),
    CUE(CATCH,"catch",.70f), CUE(MAT_SLAP,"slap",1.15f), CUE(ESCAPE,"escape",.75f),
    CUE(SHIELD,"shield",.73f), CUE(COUNTER,"counter",.74f), CUE(BOUNCE,"bounce",.72f),
    CUE(LAUNCH,"launch",.68f), CUE(MISS,"miss",.40f), CUE(CHARGE,"charge",.95f),
    CUE(FANFARE,"fanfare",.69f), CUE(WARNING,"warning",.27f),
    CUE(LIFT,"lift",.54f), CUE(HYPE,"hype",.51f),
    CUE(SOUNDS+0,"music-foundry",1.f), CUE(SOUNDS+1,"music-grid",1.f),
    CUE(SOUNDS+2,"music-spire",1.f), CUE(SOUNDS+3,"music-orbit",1.f),
    CUE(SOUNDS+4,"music-marquee",1.f)
};
static const kilix_game_music_scene_spec scenes[]={
    {0,SOUNDS+0,0,.67f,true}, {1,SOUNDS+1,0,.67f,true},
    {2,SOUNDS+2,0,.67f,true}, {3,SOUNDS+3,0,.67f,true},
    {4,SOUNDS+4,0,.74f,true}
};
_Static_assert(sizeof bank/sizeof *bank==SOUNDS+KW_STAGES+1,"cue count");

static const kc_bank mix={bank,scenes,SOUNDS,KW_STAGES+1,CANCEL,STEP_IN,LAUNCH};

bool kw_sound_init(kilix_game_audio *a,const char *root,bool offline,
                   char *error,size_t error_size)
{
    if (!kc_mix_init(a,&mix,root,offline,error,error_size)) return false;
    /* Leave headroom for the bell, audience and win jingle sounding together. */
    kilix_game_audio_set_bus(a,KILIX_GAME_AUDIO_BUS_MASTER,.82f);
    return true;
}

void kw_sound_step(kilix_game_audio *a,const kw_game *g)
{
    bool paused=g->screen==PAUSED ||
        ((g->screen==OPTIONS || g->screen==GUIDE) && g->previous==PAUSED);
    bool ring=paused || g->screen==RING || g->screen==FACEOFF ||
              g->screen==DEMO || g->screen==RESULT;
    uint32_t scene=ring?(uint32_t)g->match.stage:KW_STAGES;
    float music=(float)g->save.setting[MUSIC]*.1f*(paused?.48f:1.f);
    float fx=(float)g->save.setting[EFFECTS]*.1f;
    float pan=(float)(g->match.p[0].pos.x+g->match.p[1].pos.x)/(MAT_X*U*3);
    kc_mix_step(a,&mix,(kc_mix){scene,g->tick,g->sounds,music,fx,pan});
}
