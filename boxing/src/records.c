#include "game.h"
#include "kilix_state_codec.h"

enum { KB_SAVE_BYTES=256 };
#define KB_VERSION UINT32_C(0x0158424b)

static bool field(kilixstate_reader *r,int *value,int max)
{
    int32_t n;
    if (!kilixstate_read_i32(r,&n) || n<0 || n>=max) return false;
    *value=n;
    return true;
}

static bool decode(kb_save *out,const uint8_t *data,size_t length)
{
    kb_save s={0};
    kilixstate_reader r;
    kilixstate_reader_init(&r,data,length);
    uint32_t version;
    if (!kilixstate_read_u32(&r,&version) || version!=KB_VERSION ||
        !kilixstate_read_u32(&r,&s.wins) || !kilixstate_read_u32(&r,&s.losses) ||
        !kilixstate_read_u32(&r,&s.draws) || !kilixstate_read_u32(&r,&s.knockouts) ||
        s.knockouts>s.wins || !kilixstate_read_u32(&r,&s.clears) ||
        s.clears>=(1u<<KF_COUNT)) return false;
    for (int i=0;i<KB_SETTINGS;i++)
        if (!field(&r,s.setting+i,kb_choices[i])) return false;
    for (int i=0;i<KB_DRILLS;i++)
        if (!field(&r,s.high+i,100000) || !field(&r,s.trainee+i,KF_COUNT)) return false;
    if (!kilixstate_read_bool(&r,&s.active)) return false;
    if (s.active) {
        kb_tour *t=&s.tour;
        if (!field(&r,&t->hero,KF_COUNT) || !field(&r,&t->leg,KB_PATH) ||
            !field(&r,&t->difficulty,3) || !field(&r,&t->warmup,4) ||
            !field(&r,&t->kos,t->leg+1)) return false;
        unsigned seen=1u<<t->hero;
        for (int i=0;i<KB_PATH;i++) {
            if (!field(&r,t->rivals+i,KF_COUNT)) return false;
            unsigned bit=1u<<t->rivals[i];
            if ((seen&bit) || (t->rivals[i]%KF_CREW==4)!=(i>=3)) return false;
            seen|=bit;
        }
        if (t->rivals[KB_PATH-1]!=kb_final(t->hero)) return false;
    }
    if (kilixstate_reader_remaining(&r)) return false;
    *out=s;
    return true;
}

void kb_load(kb_game *g,kilixstate_store *store,const char *base)
{
    kilixstate_options opts;
    kilixstate_options_init(&opts);
    opts.app_id="kilix-boxing";
    opts.filename="corner.kb";
    opts.max_payload=KB_SAVE_BYTES;
    opts.base_directory=base;
    if (kilixstate_store_init(store,&opts)!=KILIXSTATE_OK) {
        g->save_error=true;
        return;
    }
    size_t n=0;
    uint8_t data[KB_SAVE_BYTES];
    kilixstate_result status=kilixstate_load(store,data,sizeof data,&n);
    if (status==KILIXSTATE_NOT_FOUND) return;
    if (status!=KILIXSTATE_OK || !decode(&g->save,data,n)) {
        /* Never replace an unknown version or a damaged record on exit. */
        kilixstate_store_close(store);
        g->save_error=true;
    }
}

bool kb_store(kb_game *g,kilixstate_store *store)
{
    if (!g->dirty) return !g->save_error;
    if (!store || !store->initialized) { g->save_error=true; return false; }
    uint8_t data[KB_SAVE_BYTES];
    kilixstate_writer w;
    kilixstate_writer_init(&w,data,sizeof data);
    const kb_save *s=&g->save;
    kilixstate_write_u32(&w,KB_VERSION);
    kilixstate_write_u32(&w,s->wins);
    kilixstate_write_u32(&w,s->losses);
    kilixstate_write_u32(&w,s->draws);
    kilixstate_write_u32(&w,s->knockouts);
    kilixstate_write_u32(&w,s->clears);
    for (int i=0;i<KB_SETTINGS;i++) kilixstate_write_i32(&w,s->setting[i]);
    for (int i=0;i<KB_DRILLS;i++) {
        kilixstate_write_i32(&w,s->high[i]);
        kilixstate_write_i32(&w,s->trainee[i]);
    }
    kilixstate_write_bool(&w,s->active);
    if (s->active) {
        const kb_tour *t=&s->tour;
        kilixstate_write_i32(&w,t->hero);
        kilixstate_write_i32(&w,t->leg);
        kilixstate_write_i32(&w,t->difficulty);
        kilixstate_write_i32(&w,t->warmup);
        kilixstate_write_i32(&w,t->kos);
        for (int i=0;i<KB_PATH;i++) kilixstate_write_i32(&w,t->rivals[i]);
    }
    g->save_error=kilixstate_writer_result(&w)!=KILIXSTATE_CODEC_OK ||
        kilixstate_save(store,data,w.offset)!=KILIXSTATE_OK;
    if (!g->save_error) g->dirty=false;
    return !g->save_error;
}
