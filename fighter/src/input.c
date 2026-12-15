#include "arcade.h"

static void pointer(kf_input *in,kf_arcade *a,kf_keys *key)
{
    if (!in->mouse_move && !in->mouse_click) return;
    int index=kf_cursor_at(a,in->mouse_x,in->mouse_y);
    if (index>=0) {
        if (a->screen==STAGES) a->stage=index;
        else if (a->screen==SELECT) a->pick[a->choosing]=index;
        else a->cursor=index;
        if (in->mouse_click) {
            if (a->screen==OPTIONS && a->cursor<SETTINGS)
                key->tap|=in->mouse_x<611?LEFT:RIGHT;
            else key->tap|=OK;
        }
    } else if (in->mouse_click && (a->screen==RECORDS ||
                a->screen==FACEOFF || a->screen==GUIDE || a->screen==DEMO))
        key->tap|=OK;
    if (a->screen==TITLE) a->idle=0;
    in->mouse_move=in->mouse_click=false;
}

void kf_input_step(kf_input *in,kf_arcade *a)
{
    kf_keys keys[2];
    kf_input_read(in,keys,a->screen==ARENA,a->screen==BREAK,a->mode==LOCAL);
    kf_input_layout(in,a->layout,a->mode==LOCAL);
    pointer(in,a,&keys[0]);
    kf_step(a,keys);
}
