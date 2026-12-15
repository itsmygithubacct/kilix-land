#include "host.h"
#include "preview.h"
#include "sound.h"

static bool load(kc_host *h)
{
    return kf_paint_init(&h->paint,h->root);
}

static void start(kc_host *h,uint32_t seed)
{
    kf_arcade *a=h->state;
    kf_init(a,seed^KF_DEFAULT_SEED);
    if (!h->transient) kf_open_store(a,&h->store,NULL);
    if (h->demo) kf_demo(a);
    if (!h->silent && kf_sound_init(&h->audio,h->root,false,
                                    h->audio_error,sizeof h->audio_error))
        kf_sound_step(&h->audio,a);
}

static void save(kc_host *h)
{
    kf_arcade *a=h->state;
    (void)kf_save_store(a,&h->store);
    h->save_error=a->save_error;
}

static void step(kc_host *h)
{
    kf_arcade *a=h->state;
    kf_input_step(&h->input,a);
    kf_sound_step(&h->audio,a);
    if (kc_save_due(h,a->screen,a->dirty && a->screen!=OPTIONS)) save(h);
    h->playing=a->screen==ARENA;
    h->quit=a->quit;
}

static void draw(kc_host *h)
{
    kf_draw(&h->paint,h->state);
}

int main(int argc,char **argv)
{
    static kf_arcade game;
    static const kc_driver driver={
        .id="kilix-fighter",.version="Kilix Fighter 0.1.0",.q_quits=true,
        .env="KILIX_FIGHTER_ASSETS",.asset_dir="assets/fighter",
        .installed_dir="../share/kilix-fighter",
        .controls="    Movement, hand, foot, signature, guard. Either layout works solo.",
        .load=load,.start=start,.step=step,.draw=draw,.save=save,
        .headless=kf_headless,.preview=kf_preview
    };
    return kc_run(argc,argv,&driver,&game);
}
