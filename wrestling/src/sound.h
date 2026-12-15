#ifndef KW_SOUND_H
#define KW_SOUND_H

#include "tour.h"
#include "kilix_game_audio.h"

bool kw_sound_init(kilix_game_audio *a,const char *root,bool offline,
                   char *error,size_t error_size);
void kw_sound_step(kilix_game_audio *a,const kw_game *g);

#endif
