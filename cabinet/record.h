#ifndef KILIX_CABINET_RECORD_H
#define KILIX_CABINET_RECORD_H

#include "canvas.h"
#include "kilix_game_audio.h"
#include <stdio.h>

/* Feed one tick of raw RGBA to stdout and interleaved stereo PCM to pcm. */
bool kc_record_frame(const kf_paint *v,kilix_game_audio *audio,FILE *pcm);

#endif
