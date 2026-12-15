#include "controller.h"

#include <string.h>

const kf_labels *kf_controls(kf_layout layout,int side)
{
    static const kf_labels wasd={"A","D","W","S","F","G","H","R",
                                 "M","T","V","Enter","Esc","Esc"};
    static const kf_labels arrows={"Left","Right","Up","Down","J","K","L","I",
                                   "M","T","V","Enter","Esc","Esc"};
    static const kf_labels pad={"Left","Right","Up","Down","A","B","X","Y",
                                "LB","RB","Select","A","B","Start"};
    if (layout==KF_PAD) return &pad;
    return layout==KF_ARROWS || (layout==KF_DEFAULT && side)?&arrows:&wasd;
}

void kf_input_layout(const kf_input *in,kf_layout layout[2],bool local)
{
    layout[0]=local?in->source[0]:in->solo;
    layout[1]=in->source[1];
}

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

void kf_input_focus(kf_input *in,bool focused)
{
    if (in->unfocused==!focused) return;
    in->unfocused=!focused;
    if (!focused) in->focus_lost=true;
    memset(in->keyboard,0,sizeof in->keyboard);
    memset(in->expires,0,sizeof in->expires);
    memset(in->repeat,0,sizeof in->repeat);
    memset(in->repeat_direction,0,sizeof in->repeat_direction);
    in->mouse_click=in->mouse_move=false;
    for (int i=0;i<2;++i) in->pad[i].tap=0;
}

void kf_input_event(kf_input *in,const kittyin_event *ev)
{
    if (ev->kind==KITTYIN_EVENT_FOCUS) {
        kf_input_focus(in,ev->data.focus.focused);
        return;
    }
    if (in->unfocused || ev->kind!=KITTYIN_EVENT_KEY) return;
    const kittykb_event *e=&ev->data.key;
    int side=0;
    /* Physical positions take precedence when the terminal reports them.
     * This keeps an AZERTY left key distinct from the unbound Q position. */
    uint32_t key=e->base_layout_key?e->base_layout_key:e->key;
    unsigned bit=binding(key,&side);
    if ((kittykb_event_matches_key(e,'c') || kittykb_event_matches_key(e,'C')) &&
        (e->modifiers & KITTYKB_MOD_CTRL)) {
        side=0;
        bit=QUIT;
    }
    if (!bit) return;
    kf_keys *keys=&in->keyboard[side];
    if (e->action==KITTYKB_ACTION_PRESS && (bit&(LEFT|RIGHT|UP|DOWN|HAND|FOOT|ART|GUARD)))
        in->solo=in->source[side]=side?KF_ARROWS:KF_WASD;
    /* Bridge the initial keyboard repeat delay on legacy terminals, then
     * expire promptly between repeat reports. A reversal stops the old key. */
    if (in->legacy && e->action!=KITTYKB_ACTION_RELEASE) {
        if (bit & (LEFT|RIGHT|UP|DOWN|GUARD)) {
            unsigned opposite=bit==LEFT?RIGHT:bit==RIGHT?LEFT:bit==UP?DOWN:bit==DOWN?UP:0;
            keys->held&=~opposite;
            for (int i=0;i<8;++i) if (bit==(1u<<i))
                in->expires[side][i]=(keys->held&bit) || e->action==KITTYKB_ACTION_REPEAT?8:32;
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

/* Optional profiles are jsN's number, followed by the eight button
 * numbers in A, B, X, Y, LB, RB, Select, Start order. Zero means auto
 * internally, so store the physical device number plus one. */
static bool number(const char **s,unsigned *out)
{
    if (**s<'0' || **s>'9') return false;
    unsigned value=0;
    do {
        value=value*10u+(unsigned)(**s-'0');
        if (value>UINT8_MAX) return false;
        ++*s;
    } while (**s>='0' && **s<='9');
    *out=value;
    return true;
}

bool kf_map_pads(kf_input *in,const char *first,const char *second)
{
    const char *profiles[2]={first,second};
    kf_pad_map map[2]={0};
    for (int i=0;i<2;++i) {
        const char *s=profiles[i];
        if (!s || !*s) continue;
        unsigned device;
        if (!number(&s,&device) || device>=KITTYIN_GAMEPAD_CAPACITY) return false;
        map[i].device=device+1;
        bool custom=*s!=0;
        for (unsigned k=0;k<8;k++) {
            unsigned button=k;
            if (custom && (*s++!=(k?',':':') || !number(&s,&button))) return false;
            for (unsigned j=0;j<k;j++) if (map[i].button[j]==button) return false;
            map[i].button[k]=(uint8_t)button;
        }
        if (*s) return false;
    }
    if (map[0].device && map[0].device==map[1].device) return false;
    memcpy(in->map,map,sizeof map);
    return true;
}

static int pad_slot(const kf_input *in,const kittyin_gamepad_event *e)
{
    unsigned device=e->gamepad+1u;
    for (int i=0;i<2;++i)
        if (in->pad[i].device==device) return i;
    if (e->kind==KITTYIN_GAMEPAD_DISCONNECTED) return -1;
    for (int i=0;i<2;++i) if (in->map[i].device==device) return i;
    for (int j=0;j<2;++j) {
        int i=(e->gamepad==1)?1-j:j;
        if (!in->pad[i].device && !in->map[i].device) return i;
    }
    return -1;
}

static unsigned pad_direction(const kf_pad *pad)
{
    unsigned bits=0;
    for (int i=0; i<=6; i+=6) {
        if (pad->axis[i]<0) bits|=LEFT;
        if (pad->axis[i]>0) bits|=RIGHT;
        if (pad->axis[i+1]<0) bits|=UP;
        if (pad->axis[i+1]>0) bits|=DOWN;
    }
    return bits;
}

void kf_input_pad(kf_input *in,const kittyin_gamepad_event *e)
{
    if (e->gamepad>=KITTYIN_GAMEPAD_CAPACITY) return;
    int i=pad_slot(in,e);
    if (i<0) return;
    kf_pad *pad=in->pad+i;
    pad->device=e->gamepad+1u;
    unsigned edge=0;
    if (e->kind==KITTYIN_GAMEPAD_DISCONNECTED) {
        *pad=(kf_pad){0};
        if (!in->unfocused) in->focus_lost=true;
    } else if (e->kind==KITTYIN_GAMEPAD_AXIS && e->control<8) {
        unsigned prev=pad_direction(pad);
        int *axis=pad->axis+e->control;
        /* Separate engage and release thresholds prevent jitter from
         * manufacturing the second tap of a dash or sprint. */
        if (e->value>13500) *axis=1;
        else if (e->value< -13500) *axis=-1;
        else if (*axis*e->value<9500) *axis=0;
        edge=pad_direction(pad)&~prev;
    } else if (e->kind==KITTYIN_GAMEPAD_BUTTON) {
        static const unsigned buttons[]={HAND,FOOT,ART,GUARD,MODE,RESET,BOXES,PAUSE};
        unsigned bit=0;
        for (unsigned b=0;b<8;++b)
            if (e->control==(in->map[i].device?in->map[i].button[b]:b)) bit=buttons[b];
        if (!e->value) pad->held&=~bit;
        else {
            edge=bit&~pad->held;
            pad->held|=bit;
        }
    }
    if (!e->initial && !in->unfocused && edge) {
        in->solo=in->source[i]=KF_PAD;
        pad->tap|=edge;
    }
}

unsigned kf_menu_taps(const kf_keys keys[2],int *delay)
{
    unsigned tap=keys[0].tap|keys[1].tap;
    if (*delay>0) {
        --*delay;
        if (((tap|keys[0].held|keys[1].held)&(HAND|FOOT)) && *delay<8) *delay=8;
        tap&=~(unsigned)(HAND|FOOT);
    }
    return tap;
}

void kf_input_read(kf_input *in,kf_keys keys[2],bool match,bool paused,bool local)
{
    if (in->unfocused || in->focus_lost) {
        keys[0]=keys[1]=(kf_keys){0};
        if (in->focus_lost && match) keys[0].tap=PAUSE;
        in->focus_lost=in->mouse_move=in->mouse_click=false;
        for (int i=0;i<2;++i) in->pad[i].tap=in->keyboard[i].tap=0;
        return;
    }
    for (int i=0;i<2;++i) {
        keys[i]=in->keyboard[i];
        if (in->legacy) for (int j=0;j<8;++j) {
            uint8_t *life=&in->expires[i][j];
            if (!match && *life>8) *life=8;
            if (*life && !--*life) in->keyboard[i].held&=~(1u<<j);
        }
        keys[i].held|=in->pad[i].held | pad_direction(&in->pad[i]);
        keys[i].tap|=in->pad[i].tap;
        if ((in->pad[i].tap & PAUSE) && !match && !paused)
            keys[i].tap|=OK;
        in->keyboard[i].tap=in->pad[i].tap=0;
        unsigned dir=keys[i].held & (LEFT|RIGHT|UP|DOWN);
        if (match || !dir || in->repeat_direction[i]!=dir) {
            in->repeat[i]=20;
            in->repeat_direction[i]=dir;
        } else if (--in->repeat[i]<=0) {
            in->repeat[i]=6;
            keys[i].tap|=dir;
        }
    }
    if (match && !local) {
        keys[0].tap|=keys[1].tap;
        keys[0].held|=keys[1].held;
        keys[1]=(kf_keys){0};
    }
}
