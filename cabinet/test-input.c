#include "host.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static kf_input in;
static kf_keys keys[2];

static void pad(uint8_t device,kittyin_gamepad_event_kind kind,uint8_t control,int16_t value)
{
    kittyin_gamepad_event event={.gamepad=device,.kind=kind,.control=control,.value=value};
    kf_input_pad(&in,&event);
}

static void key(uint32_t symbol,uint32_t physical)
{
    kittyin_event e={.kind=KITTYIN_EVENT_KEY,
        .data.key={.key=symbol,.base_layout_key=physical,.action=KITTYKB_ACTION_PRESS}};
    kf_input_event(&in,&e);
}

static void read_match(void)
{
    kf_input_read(&in,keys,true,false,true);
}

static void focus(void)
{
    in=(kf_input){0};
    pad(0,KITTYIN_GAMEPAD_AXIS,0,15600);
    read_match();
    assert(keys[0].tap==RIGHT && keys[0].held==RIGHT);
    for (int i=0;i<16;++i) {
        pad(0,KITTYIN_GAMEPAD_AXIS,0,i%2?13400:13600);
        read_match();
        assert(!keys[0].tap && keys[0].held==RIGHT);
    }
    key('f',0);
    kf_input_focus(&in,false);
    read_match();
    assert(keys[0].tap==PAUSE && !keys[0].held);
    for (int t=0;t<90;++t) {
        pad(1,KITTYIN_GAMEPAD_BUTTON,7,(int16_t)(t%2));
        pad(1,KITTYIN_GAMEPAD_AXIS,7,-31000);
        pad(0,KITTYIN_GAMEPAD_BUTTON,0,(int16_t)(t%2));
        key('g',0);
        kf_input_read(&in,keys,false,true,true);
        assert(!(keys[0].held|keys[0].tap|keys[1].held|keys[1].tap));
    }
    kf_input_focus(&in,true);
    read_match();
    assert(keys[0].held==(RIGHT|HAND) && keys[1].held==(UP|PAUSE));
    assert(!keys[0].tap && !keys[1].tap);
    pad(0,KITTYIN_GAMEPAD_AXIS,0,9000);
    pad(0,KITTYIN_GAMEPAD_BUTTON,0,0);
    read_match();
    assert(!keys[0].held);
    pad(0,KITTYIN_GAMEPAD_AXIS,0,-18200);
    pad(0,KITTYIN_GAMEPAD_BUTTON,0,1);
    read_match();
    assert(keys[0].tap==(LEFT|HAND));
    kf_input_focus(&in,false);
    pad(1,KITTYIN_GAMEPAD_DISCONNECTED,0,0);
    read_match();
    kf_input_focus(&in,true);
    read_match();
    assert(!keys[1].held && !keys[0].tap);
    puts("PASS pad focus, held controls, disconnect and stick hysteresis");
}

static void profiles(void)
{
    in=(kf_input){0};
    pad(2,KITTYIN_GAMEPAD_BUTTON,0,1);
    pad(3,KITTYIN_GAMEPAD_BUTTON,1,1);
    read_match();
    assert(keys[0].tap==HAND && keys[1].tap==FOOT);
    in=(kf_input){0};
    assert(!kf_map_pads(&in,"0","0"));
    assert(!kf_map_pads(&in,"4",NULL));
    assert(!kf_map_pads(&in,"1:1,0,0,3,4,5,6,7",NULL));
    assert(!kf_map_pads(&in,NULL,"1:1,0"));
    assert(!kf_map_pads(&in,NULL,"2:0,1,2,3,4,5,6,256"));
    assert(kf_map_pads(&in,"3:2,0,1,3,4,5,8,9","0"));
    pad(1,KITTYIN_GAMEPAD_BUTTON,0,1);
    pad(3,KITTYIN_GAMEPAD_BUTTON,2,1);
    pad(0,KITTYIN_GAMEPAD_BUTTON,3,1);
    read_match();
    assert(keys[0].tap==HAND && keys[1].tap==GUARD);
    pad(3,KITTYIN_GAMEPAD_BUTTON,7,1);
    read_match();
    assert(!keys[0].tap);
    pad(3,KITTYIN_GAMEPAD_BUTTON,9,1);
    read_match();
    assert(keys[0].tap==PAUSE);
    puts("PASS four joystick slots, explicit assignments and custom button order");
}

static void keyboards(void)
{
    in=(kf_input){0};
    key('q',0);
    key('Q','q');
    key('a','q');
    read_match();
    assert(!keys[0].tap && !keys[0].held);
    key(0x430,'f');
    key('z','w');
    key('q','a');
    key('J',0);
    read_match();
    assert(keys[0].tap==(HAND|UP|LEFT) && keys[1].tap==HAND);
    kf_layout layout[2];
    kf_input_layout(&in,layout,false);
    assert(layout[0]==KF_ARROWS && !strcmp(kf_controls(layout[0],0)->hand,"J"));
    kf_input_layout(&in,layout,true);
    assert(layout[0]==KF_WASD && layout[1]==KF_ARROWS);
    pad(1,KITTYIN_GAMEPAD_BUTTON,2,1);
    kf_input_layout(&in,layout,false);
    assert(layout[0]==KF_PAD && !strcmp(kf_controls(layout[0],0)->art,"X"));
    in=(kf_input){.legacy=true};
    key('d',0);
    for (int i=0;i<29;++i) {
        read_match();
        assert(keys[0].held==RIGHT && keys[0].tap==(i?0u:RIGHT));
    }
    key('d',0);
    read_match();
    assert(keys[0].held==RIGHT && !keys[0].tap);
    key('a',0);
    read_match();
    assert(keys[0].held==LEFT);
    key('a',0);
    for (int i=0;i<9;++i) read_match();
    assert(!keys[0].held);
    kittyin_event e={.kind=KITTYIN_EVENT_KEY,.data.key={.key='c',
        .modifiers=KITTYKB_MOD_CTRL,.action=KITTYKB_ACTION_PRESS}};
    kf_input_event(&in,&e);
    read_match();
    assert(keys[0].tap==QUIT);
    puts("PASS keyboard layouts, source labels, legacy repeats, unbound Q and Ctrl+C");
}

static void retries(void)
{
    kc_host h={0};
    assert(!kc_save_due(&h,1,true));
    h.store.initialized=true;
    assert(kc_save_due(&h,1,true));
    h.save_error=true;
    for (int i=1;i<3*KF_HZ;++i) assert(!kc_save_due(&h,1,true));
    assert(kc_save_due(&h,1,true));
    assert(!kc_save_due(&h,1,true) && kc_save_due(&h,2,true));
    h.save_error=false;
    assert(!kc_save_due(&h,2,false) && kc_save_due(&h,2,true));
    h.transient=true;
    assert(!kc_save_due(&h,3,true));
    puts("PASS bounded save retries and immediate retry on screen changes");
}

int main(void)
{
    focus();
    profiles();
    keyboards();
    retries();
    return 0;
}
