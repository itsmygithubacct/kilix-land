#ifndef KILIX_CABINET_HOST_H
#define KILIX_CABINET_HOST_H

#include "canvas.h"
#include "controller.h"
#include "kilix_game_audio.h"
#include "kilix_state.h"

/* The games share a 960x540 cabinet, the Kitty/Kilix host, input layouts,
 * task suspension, audio lifetime, CLI, asset discovery and save lifetime.
 * Each driver owns its rules, screens, drawing and persistent data format. */
typedef struct kc_host {
    void *state;
    kf_input input;
    kf_paint paint;
    kilix_game_audio audio;
    kilixstate_store store;
    int save_screen, retry_ticks;
    bool silent, transient, demo, no_pads, playing, quit, save_error;
    char root[4096], audio_error[256];
} kc_host;

typedef struct kc_driver {
    const char *id,*version,*env,*asset_dir,*installed_dir,*controls;
    bool q_quits;
    bool (*load)(kc_host *);
    void (*start)(kc_host *,uint32_t seed);
    void (*step)(kc_host *);
    void (*draw)(kc_host *);
    void (*save)(kc_host *);
    bool (*headless)(kf_paint *,int);
    bool (*preview)(kf_paint *,const char *);
} kc_driver;

bool kc_save_due(kc_host *h,int screen,bool dirty);
int kc_run(int argc,char **argv,const kc_driver *driver,void *state);

#endif
