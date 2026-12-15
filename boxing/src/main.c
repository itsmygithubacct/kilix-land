#include "draw.h"
#include "host.h"
#include "sound.h"

static bool load(kc_host *h)
{
    return kb_paint_init(&h->paint,h->root);
}

static void start(kc_host *h,uint32_t seed)
{
    kb_game *g=h->state;
    kb_init(g,seed^KB_SEED);
    if (!h->transient) kb_load(g,&h->store,NULL);
    if (h->demo) kb_demo(g);
    if (!h->silent && kb_sound_init(&h->audio,h->root,false,
                                   h->audio_error,sizeof h->audio_error))
        kb_sound_step(&h->audio,g);
}

static void save(kc_host *h)
{
    kb_game *g=h->state;
    (void)kb_store(g,&h->store);
    h->save_error=g->save_error;
}

static void step(kc_host *h)
{
    kb_game *g=h->state;
    kb_input(&h->input,g);
    kb_sound_step(&h->audio,g);
    if (kc_save_due(h,g->screen,g->dirty && g->screen!=OPTIONS)) save(h);
    h->playing=g->screen==ARENA || g->screen==TRAIN;
    h->quit=g->quit;
}

static void draw(kc_host *h)
{
    kb_draw(&h->paint,h->state);
}

int main(int argc,char **argv)
{
    static kb_game game;
    static const kc_driver driver={
        .id="kilix-boxing",.version="Kilix Boxing 1.0.0",.env="KILIX_BOXING_ASSETS",
        .asset_dir="assets/boxing",.installed_dir="../share/kilix-boxing",
        .controls="    Jab, cross, hook, guard. Down + punch targets the body.\n"
                  "    Up + hook throws an uppercut. Guard + hook spends a full gold bar.\n"
                  "    Double tap to dash. Up slips, Down ducks. Either layout in solo.\n"
                  "    Try Boxing school, four drills or free sparring. T resets. M changes partner.\n"
                  "    V shows sparring reach or opens the instant replay from the scorecard.\n"
                  "    Beat the count by tapping a punch when the marker crosses green.",
        .load=load,.start=start,.step=step,.draw=draw,.save=save,
        .headless=kb_headless,.preview=kb_preview
    };
    return kc_run(argc,argv,&driver,&game);
}
