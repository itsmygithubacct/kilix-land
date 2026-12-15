#ifndef KILIX_CABINET_MIX_H
#define KILIX_CABINET_MIX_H

#include "kilix_game_audio.h"

/* Cue indices run from UI through game sounds, then one loop per scene.
 * Only a subset of the game sounds follows the action across the stage. */
typedef struct kc_bank {
    const kilix_game_audio_cue_spec *cues;
    const kilix_game_music_scene_spec *scenes;
    unsigned effects, music, last_ui, first_pan, last_pan;
} kc_bank;

typedef struct kc_mix {
    unsigned scene, tick, events;
    float music, effects, pan;
} kc_mix;

bool kc_mix_init(kilix_game_audio *audio,const kc_bank *bank,const char *root,
                 bool offline,char *error,size_t error_size);
void kc_mix_step(kilix_game_audio *audio,const kc_bank *bank,kc_mix mix);

#endif
