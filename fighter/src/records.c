#include "arcade.h"
#include "kilix_state_codec.h"

enum { SAVE_SIZE=64+KILIX_SCORE_TABLE_ENCODED_MAX };
#define SAVE_TAG UINT32_C(0x0146464b)

static bool decode(kf_save *save,const uint8_t *bytes,size_t n)
{
    kilixstate_reader r;
    kilixstate_reader_init(&r,bytes,n);
    uint32_t tag,mask;
    kf_save next={0};
    if (!kilixstate_read_u32(&r,&tag) || tag!=SAVE_TAG ||
        !kilixstate_read_u32(&r,&mask) || mask >= (1u<<KF_COUNT))
        return false;
    next.clears=mask;
    for (int i=0;i<SETTINGS;++i) {
        static const int max_setting[]={2,2,10,10,1};
        uint8_t value;
        if (!kilixstate_read_u8(&r,&value) || value>max_setting[i]) return false;
        next.setting[i]=value;
    }
    if (!kilix_score_table_decode(bytes+r.offset,kilixstate_reader_remaining(&r),&next.table) ||
        next.table.capacity != KF_RECORDS) return false;
    for (unsigned i=0;i<next.table.count;++i) {
        const kilix_score_entry *s=&next.table.entries[i];
        if (s->detail>=KF_COUNT || s->stamp>2) return false;
    }
    *save=next;
    return true;
}

void kf_open_store(kf_arcade *a,kilixstate_store *store,const char *base)
{
    kilixstate_options opts;
    kilixstate_options_init(&opts);
    opts.app_id="kilix-fighter";
    opts.filename="records.kf";
    opts.base_directory=base;
    opts.max_payload=SAVE_SIZE;
    if (kilixstate_store_init(store,&opts)!=KILIXSTATE_OK) {
        a->save_error=true;
        return;
    }
    uint8_t bytes[SAVE_SIZE];
    size_t size=0;
    kilixstate_result res=kilixstate_load(store,bytes,sizeof bytes,&size);
    if (res==KILIXSTATE_NOT_FOUND) return;
    /* Keep unrecognized records intact. Let the player finish the session
     * with in-memory settings if storage is unavailable or a newer version. */
    if (res!=KILIXSTATE_OK || !decode(&a->save,bytes,size)) {
        a->save_error=true;
        kilixstate_store_close(store);
    }
}

bool kf_save_store(kf_arcade *a,kilixstate_store *store)
{
    if (!a->dirty) return !a->save_error;
    if (!store || !store->initialized) {
        a->save_error=true;
        a->dirty=false;
        return false;
    }
    uint8_t bytes[SAVE_SIZE];
    size_t n=0;
    kilixstate_writer w;
    kilixstate_writer_init(&w,bytes,sizeof bytes);
    kilixstate_write_u32(&w,SAVE_TAG);
    kilixstate_write_u32(&w,a->save.clears);
    for(int i=0;i<SETTINGS;i++)
        kilixstate_write_u8(&w,(uint8_t)a->save.setting[i]);
    bool ok=kilixstate_writer_result(&w)==KILIXSTATE_CODEC_OK &&
        kilix_score_table_encode(&a->save.table,bytes+w.offset,
                                  kilixstate_writer_remaining(&w),&n) &&
        kilixstate_save(store,bytes,w.offset+n)==KILIXSTATE_OK;
    a->dirty=false;
    a->save_error=!ok;
    return ok;
}
