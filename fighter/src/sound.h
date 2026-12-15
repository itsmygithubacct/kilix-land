#ifndef FIGHTER_SOUND_H
#define FIGHTER_SOUND_H

#include "arcade.h"
#include "kilix_game_audio.h"

enum { KF_MUSIC_MENU=KF_WORLDS, KF_CUES=S_COUNT+KF_WORLDS+1 };

bool kf_sound_init(kilix_game_audio *audio,const char *root,bool offline,
                   char *error,size_t error_size);
void kf_sound_step(kilix_game_audio *audio,const kf_arcade *a);

#endif
