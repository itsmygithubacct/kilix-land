#ifndef KILIX_BOXING_SOUND_H
#define KILIX_BOXING_SOUND_H

#include "game.h"
#include "kilix_game_audio.h"

bool kb_sound_init(kilix_game_audio *a,const char *root,bool offline,
                   char *error,size_t error_size);
void kb_sound_step(kilix_game_audio *a,const kb_game *g);

#endif
