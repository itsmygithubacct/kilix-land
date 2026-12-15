#include "draw.h"
#include "host.h"
#include "sound.h"

static bool load(kc_host *h)
{
    char cast[4096];
    return kilix_game_data_root_from_executable("KILIX_FIGHTER_ASSETS",
        "assets/fighter","../share/kilix-fighter",cast,sizeof cast) &&
        kw_paint_init(&h->paint,h->root,cast);
}

static void start(kc_host *h,uint32_t seed)
{
    kw_game *g=h->state;
    kw_init(g,seed^KW_SEED);
    if (!h->transient) kw_load(g,&h->store,NULL);
    if (h->demo) kw_demo(g);
    if (!h->silent && kw_sound_init(&h->audio,h->root,false,
                                   h->audio_error,sizeof h->audio_error))
        kw_sound_step(&h->audio,g);
}

static void save(kc_host *h)
{
    kw_game *g=h->state;
    (void)kw_store(g,&h->store);
    h->save_error=g->save_error;
}

static void step(kc_host *h)
{
    kw_game *g=h->state;
    kw_input_step(&h->input,g);
    kw_sound_step(&h->audio,g);
    if (kc_save_due(h,g->screen,g->dirty && g->screen!=OPTIONS)) save(h);
    h->playing=g->screen==RING;
    h->quit=g->quit;
}

static void draw(kc_host *h)
{
    kw_draw(&h->paint,h->state);
}

int main(int argc,char **argv)
{
    static kw_game game;
    static const kc_driver driver={
        .id="kilix-wrestling",.version="Kilix Wrestling 1.0.0",
        .env="KILIX_WRESTLING_ASSETS",.asset_dir="assets/wrestling",
        .installed_dir="../share/kilix-wrestling",
        .controls="    Walk in four directions. Double tap to run. Strike, grapple / pin,\n"
                  "    dropkick / finisher, guard. Both layouts work in solo play.\n"
                  "    Over a downed rival use G to pin or H for a submission.\n"
                  "    Press F1 for throws, reversals, top rope dives and kickouts.\n"
                  "KILIX_FIGHTER_ASSETS locates the original shared cast sheets.",
        .load=load,.start=start,.step=step,.draw=draw,.save=save,
        .headless=kw_headless,.preview=kw_preview
    };
    return kc_run(argc,argv,&driver,&game);
}
