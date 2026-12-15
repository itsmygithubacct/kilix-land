#include "mix.h"
#include "cast.h"

#include <limits.h>

bool kc_mix_init(kilix_game_audio *audio,const kc_bank *bank,const char *root,
                 bool offline,char *error,size_t error_size)
{
    if (bank->effects>sizeof(unsigned)*CHAR_BIT) return false;
    kilix_game_audio_options opts;
    kilix_game_audio_options_init(&opts);
    opts.cue_count=bank->effects+bank->music;
    opts.data.local_root=root;
    opts.cues=bank->cues;
    opts.cue_spec_count=opts.cue_count;
    opts.scenes=bank->scenes;
    opts.scene_count=bank->music;
    opts.mixer.offline=offline;
    opts.mixer.output_channels=2;
    opts.require_mixer=offline;
    return kilix_game_audio_init(audio,&opts,error,error_size);
}

void kc_mix_step(kilix_game_audio *audio,const kc_bank *bank,kc_mix mix)
{
    if (!kilix_game_audio_is_ready(audio)) return;
    if (kilix_game_audio_bus_gain(audio,KILIX_GAME_AUDIO_BUS_MUSIC)!=mix.music)
        kilix_game_audio_set_bus(audio,KILIX_GAME_AUDIO_BUS_MUSIC,mix.music);
    kilix_game_audio_set_bus(audio,KILIX_GAME_AUDIO_BUS_SFX,mix.effects);
    kilix_game_audio_set_bus(audio,KILIX_GAME_AUDIO_BUS_UI,mix.effects);
    if (audio->current_scene!=mix.scene) (void)kilix_game_audio_set_scene(audio,mix.scene);
    for (unsigned j=0;mix.effects>0 && j<bank->effects;++j) {
        if (!(mix.events&(1u<<j))) continue;
        kilix_game_audio_bus bus=j<=bank->last_ui?KILIX_GAME_AUDIO_BUS_UI:KILIX_GAME_AUDIO_BUS_SFX;
        bool positional=j>=bank->first_pan && j<=bank->last_pan;
        float pitch=positional?.95f+(float)(mix.tick%11u)*.01f:1.f;
        (void)kilix_game_audio_play_pan(audio,j,bus,1.f,pitch,positional?mix.pan:0.f);
    }
    kilix_game_audio_update(audio,1.f/(float)KF_HZ);
}
