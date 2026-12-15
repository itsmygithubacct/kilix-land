#include "tour.h"
#include "kilix_state_codec.h"

enum { PAYLOAD=96+KILIX_SCORE_TABLE_ENCODED_MAX };
#define FORMAT UINT32_C(0x0152574b)

static bool field(kilixstate_reader *r,int *out,int limit)
{
    int32_t n;
    if (!kilixstate_read_i32(r,&n) || n<0 || n>=limit) return false;
    *out=n;
    return true;
}

static bool decode(kw_save *save,const uint8_t *bytes,size_t n)
{
    kilixstate_reader r;
    kilixstate_reader_init(&r,bytes,n);
    kw_save next={0};
    uint32_t tag;
    if (!kilixstate_read_u32(&r,&tag) || tag!=FORMAT ||
        !kilixstate_read_u32(&r,&next.clears) || next.clears>=(1u<<KF_COUNT) ||
        !kilixstate_read_u32(&r,&next.victories) ||
        !kilixstate_read_u32(&r,&next.pins) ||
        !kilixstate_read_u32(&r,&next.reversals)) return false;
    for (int i=0;i<SETTINGS;++i)
        if (!field(&r,&next.setting[i],choices[i])) return false;
    if (!kilixstate_read_bool(&r,&next.active)) return false;
    if (next.active) {
        kw_run *tour=&next.resume;
        if (!field(&r,&tour->hero,KF_COUNT) ||
            !field(&r,&tour->leg,TOUR_STOPS) ||
            !field(&r,&tour->score,1000000) ||
            !field(&r,&tour->continues,10000) ||
            !field(&r,&tour->difficulty,3)) return false;
        unsigned seen=1u<<tour->hero;
        for (int i=0;i<TOUR_STOPS;++i) {
            if (!field(&r,&tour->route[i],KF_COUNT)) return false;
            unsigned bit=1u<<tour->route[i];
            if (seen&bit) return false;
            seen|=bit;
        }
        if (tour->route[TOUR_STOPS-1]!=kw_final(tour->hero)) return false;
    }
    if (!kilix_score_table_decode(bytes+r.offset,kilixstate_reader_remaining(&r),
                                  &next.records) || next.records.capacity!=KW_SCORES)
        return false;
    for (unsigned i=0;i<next.records.count;++i) {
        const kilix_score_entry *e=&next.records.entries[i];
        if (e->detail>=KF_COUNT || e->stamp>2 || e->score>1000000) return false;
    }
    *save=next;
    return true;
}

void kw_load(kw_game *g,kilixstate_store *store,const char *base)
{
    kilixstate_options options;
    kilixstate_options_init(&options);
    options.app_id="kilix-wrestling";
    options.filename="tour.kw";
    options.max_payload=PAYLOAD;
    options.base_directory=base;
    if (kilixstate_store_init(store,&options)!=KILIXSTATE_OK) {
        g->save_error=true;
        return;
    }
    uint8_t bytes[PAYLOAD];
    size_t n=0;
    kilixstate_result rc=kilixstate_load(store,bytes,sizeof bytes,&n);
    if (rc==KILIXSTATE_NOT_FOUND) return;
    if (rc!=KILIXSTATE_OK || !decode(&g->save,bytes,n)) {
        /* Retain unknown and corrupt records for recovery. */
        kilixstate_store_close(store);
        g->save_error=true;
    }
}

bool kw_store(kw_game *g,kilixstate_store *store)
{
    if (!g->dirty) return !g->save_error;
    if (!store || !store->initialized) { g->save_error=true; return false; }
    uint8_t bytes[PAYLOAD];
    size_t n=0;
    kilixstate_writer w;
    kilixstate_writer_init(&w,bytes,sizeof bytes);
    const kw_save *s=&g->save;
    kilixstate_write_u32(&w,FORMAT);
    kilixstate_write_u32(&w,s->clears);
    kilixstate_write_u32(&w,s->victories);
    kilixstate_write_u32(&w,s->pins);
    kilixstate_write_u32(&w,s->reversals);
    for (int i=0;i<SETTINGS;++i) kilixstate_write_i32(&w,s->setting[i]);
    kilixstate_write_bool(&w,s->active);
    if (s->active) {
        const kw_run *r=&s->resume;
        kilixstate_write_i32(&w,r->hero);
        kilixstate_write_i32(&w,r->leg);
        kilixstate_write_i32(&w,r->score);
        kilixstate_write_i32(&w,r->continues);
        kilixstate_write_i32(&w,r->difficulty);
        for (int i=0;i<TOUR_STOPS;++i) kilixstate_write_i32(&w,r->route[i]);
    }
    bool ok=kilixstate_writer_result(&w)==KILIXSTATE_CODEC_OK &&
        kilix_score_table_encode(&s->records,bytes+w.offset,kilixstate_writer_remaining(&w),&n)
        && kilixstate_save(store,bytes,w.offset+n)==KILIXSTATE_OK;
    if (ok) g->dirty=false;
    g->save_error=!ok;
    return ok;
}
