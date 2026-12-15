#include "arcade.h"
#include <string.h>

static unsigned binding(uint32_t k,int *side)
{
    if (k>='A' && k<='Z') k+='a'-'A';
    *side=0;
    switch(k) {
    case 'a': return LEFT;
    case 'd': return RIGHT;
    case 'w': return UP;
    case 's': return DOWN;
    case 'f': return HAND;
    case 'g': return FOOT;
    case 'h': return ART;
    case 'r': return GUARD;
    case 'q': return QUIT;
    case 'p': return PAUSE;
    case 't': return RESET;
    case 'v': return BOXES;
    case 'm': return MODE;
    case KITTYKB_KEY_F1: return HELP;
    case KITTYKB_KEY_ENTER: case ' ': return OK;
    case KITTYKB_KEY_ESCAPE: case KITTYKB_KEY_BACKSPACE: return BACK;
    default: break;
    }
    *side=1;
    switch(k) {
    case KITTYKB_KEY_UP: return UP;
    case KITTYKB_KEY_LEFT: return LEFT;
    case KITTYKB_KEY_RIGHT: return RIGHT;
    case KITTYKB_KEY_DOWN: return DOWN;
    case 'j': return HAND;
    case 'k': return FOOT;
    case 'l': return ART;
    case 'i': return GUARD;
    default: return 0;
    }
}

void kf_input_event(kf_input *in,const kittyin_event *ev)
{
    if (ev->kind==KITTYIN_EVENT_FOCUS && !ev->data.focus.focused) {
        *in=(kf_input){.focus_lost=true};
        return;
    }
    if (ev->kind!=KITTYIN_EVENT_KEY) return;
    const kittykb_event *e=&ev->data.key;
    int side=0;
    unsigned bit=binding(e->key,&side);
    if ((e->key=='c' || e->key=='C') && (e->modifiers & KITTYKB_MOD_CTRL))
        bit=QUIT;
    if (!bit) return;
    kf_keys *keys=&in->keyboard[side];
    /* Older terminals report repeated presses with no releases. Give
     * movement and guard a short lifetime between reports, and treat
     * discrete actions as taps. Full Kitty input has no such timeout. */
    if (in->legacy && e->action!=KITTYKB_ACTION_RELEASE) {
        if (bit & (LEFT|RIGHT|UP|DOWN|GUARD)) {
            for (int i=0;i<8;++i) if (bit==(1u<<i)) in->expires[side][i]=8;
        } else {
            if (e->action==KITTYKB_ACTION_PRESS) keys->tap|=bit;
            return;
        }
    }
    if (e->action==KITTYKB_ACTION_RELEASE) keys->held&=~bit;
    else {
        if (e->action==KITTYKB_ACTION_PRESS && !(keys->held & bit))
            keys->tap|=bit;
        keys->held|=bit;
    }
}

static unsigned pad_direction(const kf_pad *pad)
{
    unsigned bits=0;
    for (int i=0; i<=6; i+=6) {
        if (pad->axis[i]<-13500) bits|=LEFT;
        if (pad->axis[i]>13500) bits|=RIGHT;
        if (pad->axis[i+1]<-13500) bits|=UP;
        if (pad->axis[i+1]>13500) bits|=DOWN;
    }
    return bits;
}

void kf_input_pad(kf_input *in,const kittyin_gamepad_event *e)
{
    if (e->gamepad>1) return;
    kf_pad *pad=&in->pad[e->gamepad];
    if (e->kind==KITTYIN_GAMEPAD_DISCONNECTED) {
        *pad=(kf_pad){0};
        in->focus_lost=true;
    } else if (e->kind==KITTYIN_GAMEPAD_AXIS && e->control<8) {
        unsigned prev=pad_direction(pad);
        pad->axis[e->control]=e->value;
        if (!e->initial) pad->tap|=pad_direction(pad) & ~prev;
    } else if (e->kind==KITTYIN_GAMEPAD_BUTTON && e->control<8) {
        static const unsigned buttons[]={HAND,FOOT,ART,GUARD,MODE,RESET,BOXES,PAUSE};
        unsigned bit=buttons[e->control];
        if (!e->value) pad->held &= ~bit;
        else {
            if (!e->initial && !(pad->held & bit)) pad->tap|=bit;
            pad->held|=bit;
        }
    }
}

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
    for (int i=0;i<2;++i) {
        keys[i]=in->keyboard[i];
        if (in->legacy) for (int j=0;j<8;++j) {
            uint8_t *life=&in->expires[i][j];
            if (*life && !--*life) in->keyboard[i].held&=~(1u<<j);
        }
        keys[i].held|=in->pad[i].held | pad_direction(&in->pad[i]);
        keys[i].tap|=in->pad[i].tap;
        if ((in->pad[i].tap & PAUSE) && a->screen!=ARENA && a->screen!=BREAK)
            keys[i].tap|=OK;
        in->keyboard[i].tap=in->pad[i].tap=0;
        unsigned dir=keys[i].held & (LEFT|RIGHT|UP|DOWN);
        if (a->screen==ARENA || !dir || in->repeat_direction[i]!=dir) {
            in->repeat[i]=20;
            in->repeat_direction[i]=dir;
        } else if (--in->repeat[i]<=0) {
            in->repeat[i]=6;
            keys[i].tap|=dir;
        }
    }
    if (a->screen==ARENA && a->mode!=LOCAL) {
        keys[0].tap|=keys[1].tap;
        keys[0].held|=keys[1].held;
        keys[1]=(kf_keys){0};
    }
    pointer(in,a,&keys[0]);
    if (in->focus_lost && a->screen==ARENA) keys[0].tap|=PAUSE;
    in->focus_lost=false;
    kf_step(a,keys);
}
