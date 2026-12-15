#include "arcade.h"

#include <string.h>

const char *const kf_titles[] = {
    "Arcade", "Versus CPU", "Local versus", "Training",
    "Move list", "Records", "Options", "Quit"
};
const char *const kf_difficulties[] = {"Easy","Normal","Hard"};
const char *const kf_dummies[] = {"Stand","High guard","Low guard","CPU"};
const int kf_seconds[] = {45,60,99};
const char *const kf_setting_names[] = {
    "CPU difficulty", "Round time", "Music", "Sound effects", "Motion"
};

static int cycle(int value,int count)
{
    return (value+count)%count;
}

static void play(kf_arcade *a,kf_cue sound)
{
    a->sounds |= 1u<<sound;
}

static void enter(kf_arcade *a,kf_screen screen)
{
    a->age = a->idle = a->cursor = 0;
    a->screen = screen;
    a->menu_delay=(screen==FACEOFF || screen==RESULTS || screen==LEAVE_RUN)?KF_MENU_DELAY:0;
    if (screen==TITLE) a->cursor=a->menu;
}

void kf_init(kf_arcade *a,uint32_t seed)
{
    *a=(kf_arcade){.seed=seed, .rank=-1, .pick={0,5},
                   .save={.setting={1,1,6,8,1}}};
    kilix_score_table_init(&a->save.table,KF_RECORDS);
    enter(a,TITLE);
}

static void menu_back(kf_arcade *a)
{
    play(a,S_BACK);
    enter(a,TITLE);
}

int kf_menu_count(const kf_arcade *a)
{
    switch(a->screen) {
    case TITLE: return TITLE_ITEMS;
    case BREAK: return 5;
    case OPTIONS: return SETTINGS+1;
    case RESULTS: return 3;
    case LEAVE_RUN: return 2;
    default: return 0;
    }
}

const char *kf_menu_item(const kf_arcade *a,int i)
{
    static const char *const paused[]={"Resume","Move list","Options","Restart match","Main menu"};
    if (i<0 || i>=kf_menu_count(a)) return "";
    switch(a->screen) {
    case TITLE: return kf_titles[i];
    case LEAVE_RUN: return i?"Leave run":"Keep playing";
    case BREAK:
        if (i==3 && a->settled) return "View results";
        if (i==3 && a->mode==ARCADE && (a->bout.phase!=INTRO || a->bout.round>1))
            return "Restart (-25%)";
        return paused[i];
    case OPTIONS: return i==SETTINGS ? "Back" : kf_setting_names[i];
    case RESULTS:
        if (i==2) return "Main menu";
        if (i==1) return "Change fighters";
        if (a->mode!=ARCADE) return "Rematch";
        if (a->bout.result) return "Continue";
        return a->leg==KF_LADDER-1 ? "New run" : "Next match";
    default: return "";
    }
}

static void start_game(kf_arcade *a)
{
    if (a->mode==ARCADE) {
        a->pick[1]=a->route[a->leg];
        a->stage=a->pick[1]/KF_CREW;
    }
    a->settled=false;
    kf_bout_init(&a->bout,a->pick[0],a->pick[1],a->stage,
                 kf_seconds[a->save.setting[TIME_LIMIT]],a->mode==TRAINING,
                 kf_random(&a->seed));
    enter(a,a->mode==TRAINING?ARENA:FACEOFF);
}

void kf_start(kf_arcade *a,kf_mode mode,int one,int two,int stage)
{
    a->mode=mode;
    a->difficulty=a->save.setting[DIFFICULTY];
    a->leg=a->score=a->continues=a->earned=0;
    a->rank=-1;
    a->wins[0]=a->wins[1]=0;
    a->pick[0]=kf_clamp(one,0,KF_COUNT-1);
    a->pick[1]=kf_clamp(two,0,KF_COUNT-1);
    a->stage=kf_clamp(stage,0,KF_WORLDS-1);
    a->dummy=IDLE;
    a->boxes=false;
    if (mode==ARCADE) {
        /* Four challenger matches, then the player's home rival. When a
         * rival enters the circuit, the home hero defends the final. */
        int home=a->pick[0]/KF_CREW;
        int final=home*KF_CREW+(a->pick[0]%KF_CREW==4 ? 0 : 4);
        for (int i=0;i<KF_WORLDS;++i) {
            int world=(home+i)%KF_WORLDS;
            int enemy=world*KF_CREW+(int)(kf_random(&a->seed)%4u);
            if (i>1 && kf_random(&a->seed)%2u) enemy=world*KF_CREW+4;
            if (enemy==a->pick[0] || enemy==final)
                enemy=world*KF_CREW+(enemy%KF_CREW+1)%4;
            a->route[i]=enemy;
        }
        a->route[KF_LADDER-1]=final;
    }
    start_game(a);
}

void kf_demo(kf_arcade *a)
{
    int one=(int)(kf_random(&a->seed)%KF_COUNT);
    int two=(one+1+(int)(kf_random(&a->seed)%(KF_COUNT-1)))%KF_COUNT;
    kf_bout_init(&a->bout,one,two,two/KF_CREW,60,false,kf_random(&a->seed));
    a->boxes=false;
    enter(a,DEMO);
}

static void retry(kf_arcade *a)
{
    if (a->continues<9999) ++a->continues;
    a->score=a->score*3/4;
}

static void result(kf_arcade *a)
{
    int winner=a->bout.result;
    a->settled=true;
    if (a->mode==ARCADE && winner==1) retry(a);
    ++a->wins[winner];
    a->earned=0;
    if (a->mode==ARCADE && winner==0) {
        kf_actor *p=a->bout.p;
        int base=1000+p->life+50*p->best_combo+10*(a->bout.clock/KF_HZ);
        if (p->life==kf_cast[p->id].life) base+=1500;
        a->earned=base*(3+a->difficulty)/4;
        a->score+=a->earned;
        if (a->leg==KF_LADDER-1) {
            char tag[KILIX_SCORE_NAME_MAX+1]={0};
            const char *id=kf_cast[a->pick[0]].id;
            for(unsigned j=0;id[j] && j<KILIX_SCORE_NAME_MAX;++j)
                tag[j]=(char)(id[j]-'a'+'A');
            a->rank=kilix_score_table_insert(&a->save.table,tag,(uint64_t)a->score,
                    (uint32_t)a->pick[0],(uint32_t)a->difficulty);
            a->save.clears |= 1u<<a->pick[0];
            a->dirty=true;
        }
    }
}

static void leave(kf_arcade *a,kf_screen destination)
{
    bool clear=a->settled && a->bout.result==0 && a->leg==KF_LADDER-1;
    if (a->mode==ARCADE && !clear &&
        (a->screen!=FACEOFF || a->leg || a->continues)) {
        a->previous=a->screen;
        a->destination=destination;
        enter(a,LEAVE_RUN);
        return;
    }
    if (destination==SELECT) a->choosing=0;
    enter(a,destination);
}

static void select_fighter(kf_arcade *a,int dx,int dy,bool ok,bool back)
{
    if (back) {
        if (a->choosing) { --a->choosing; play(a,S_BACK); }
        else menu_back(a);
        return;
    }
    int *id=&a->pick[a->choosing];
    *id=cycle(*id/KF_CREW+dy,KF_WORLDS)*KF_CREW+cycle(*id%KF_CREW+dx,KF_CREW);
    if (!ok) return;
    play(a,S_CONFIRM);
    if (a->mode==ARCADE) kf_start(a,ARCADE,*id,0,0);
    else if (!a->choosing) a->choosing=1;
    else {
        a->stage=a->pick[0]/KF_CREW;
        enter(a,STAGES);
    }
}

static void options(kf_arcade *a,int dx,bool ok,bool back)
{
    int i=a->cursor;
    if (back || (i==SETTINGS && ok)) {
        enter(a,a->previous);
        play(a,S_BACK);
        return;
    }
    if (i==SETTINGS || (!dx && !ok)) return;
    int *setting=&a->save.setting[i];
    int step=dx ? dx : 1;
    if (i==MUSIC || i==EFFECTS)
        *setting=ok ? cycle(*setting+1,11) : kf_clamp(*setting+step,0,10);
    else *setting=cycle(*setting+step,i==MOTION?2:3);
    a->dirty=true;
    play(a,S_CURSOR);
}

static void arena(kf_arcade *a,const kf_keys key[2],unsigned tap)
{
    bool demo=a->screen==DEMO;
    if (demo && (tap || a->age>60*36)) {
        enter(a,TITLE);
        return;
    }
    if (!demo && (tap & (PAUSE|BACK|HELP))) {
        a->previous=BREAK;
        a->page=0;
        enter(a,tap & HELP ? GUIDE:BREAK);
        play(a,S_BACK);
        return;
    }
    kf_bout *b=&a->bout;
    int d=a->mode==ARCADE?a->difficulty:a->save.setting[DIFFICULTY];
    kf_keys input[2]={key[0],key[1]};
    if (demo) {
        input[0]=kf_cpu_input(b,0,2);
        input[1]=kf_cpu_input(b,1,2);
    } else if (a->mode==TRAINING) {
        if (tap & RESET) {
            start_game(a);
            unsigned direction=key[0].held|tap;
            if (direction&(LEFT|RIGHT)) {
                int x=(direction&RIGHT)?KF_RIGHT:KF_LEFT+88;
                b->p[0].x=(x-88)*KF_UNIT;
                b->p[1].x=x*KF_UNIT;
            }
            return;
        }
        if (tap & MODE) { a->dummy=(kf_dummy)cycle((int)a->dummy+1,DUMMY_COUNT); play(a,S_CURSOR); }
        if (tap & BOXES) a->boxes=!a->boxes;
        input[1]=(kf_keys){0};
        if (a->dummy==STAND_GUARD) input[1].held=GUARD;
        if (a->dummy==LOW_GUARD) input[1].held=DOWN|GUARD;
        if (a->dummy==SPAR) input[1]=kf_cpu_input(b,1,d);
    } else if (a->mode!=LOCAL) input[1]=kf_cpu_input(b,1,d);
    a->last[0]=input[0];
    a->last[1]=input[1];
    kf_bout_step(b,input);
    a->sounds|=b->sounds;
    if (!demo && !a->settled && (b->phase==FINISH || b->phase==COMPLETE) &&
        kd_winner(&b->rounds)>=0) result(a);
    if (b->phase==COMPLETE) {
        if (demo) enter(a,TITLE);
        else { play(a,S_VICTORY); enter(a,RESULTS); }
    }
}

void kf_step(kf_arcade *a,const kf_keys keys[2])
{
    a->sounds=0;
    ++a->tick;
    if (a->age < 10000000) ++a->age;
    unsigned tap=kf_menu_taps(keys,&a->menu_delay);
    int dx=((tap&RIGHT)!=0)-((tap&LEFT)!=0);
    int dy=((tap&DOWN)!=0)-((tap&UP)!=0);
    bool ok=(tap & (OK|HAND))!=0;
    bool back=(tap & (BACK|FOOT))!=0;
    if (tap & QUIT) { a->quit=true; return; }
    if (a->screen==DEMO || a->screen==ARENA) {
        arena(a,keys,tap);
        return;
    }
    if (tap) a->idle=0;
    int n=kf_menu_count(a);
    if (n && dy) a->cursor=cycle(a->cursor+dy,n);
    if ((dx || dy) && a->screen!=FACEOFF) play(a,S_CURSOR);
    switch(a->screen) {
    case TITLE:
        if (++a->idle>KF_DEMO_WAIT) { kf_demo(a); break; }
        a->menu=a->cursor;
        if (back) { a->cursor=a->menu=EXIT_ITEM; play(a,S_BACK); }
        else if (tap&HELP) {
            a->previous=TITLE;
            a->page=0;
            enter(a,GUIDE);
        } else if (ok) {
            play(a,S_CONFIRM);
            a->previous=TITLE;
            if (a->cursor<PLAY_MODES) {
                a->mode=(kf_mode)a->cursor;
                a->choosing=0;
                enter(a,SELECT);
            } else if (a->cursor==EXIT_ITEM) a->quit=true;
            else {
                a->page=0;
                enter(a,a->cursor==GUIDE_ITEM?GUIDE:a->cursor==RECORDS_ITEM?RECORDS:OPTIONS);
            }
        }
        break;
    case SELECT:
        select_fighter(a,dx,dy,ok,back);
        break;
    case STAGES:
        if (back) {
            enter(a,SELECT);
            play(a,S_BACK);
        } else {
            a->stage=cycle(a->stage+(dx?dx:dy),KF_WORLDS);
            if (ok) {
                play(a,S_CONFIRM);
                kf_start(a,a->mode,a->pick[0],a->pick[1],a->stage);
            }
        }
        break;
    case FACEOFF:
        if (back) { leave(a,SELECT); play(a,S_BACK); }
        else if (ok || a->age>=KF_MATCH_INTRO) enter(a,ARENA);
        break;
    case BREAK:
        if (back || (tap&PAUSE) || (ok && !a->cursor)) enter(a,ARENA);
        else if (ok) {
            play(a,S_CONFIRM);
            a->previous=BREAK;
            if (a->cursor==1) { a->page=0; enter(a,GUIDE); }
            else if (a->cursor==2) enter(a,OPTIONS);
            else if (a->cursor==3) {
                if (a->settled) { enter(a,RESULTS); break; }
                if (a->mode==ARCADE && (a->bout.phase!=INTRO || a->bout.round>1)) retry(a);
                start_game(a);
            } else leave(a,TITLE);
        }
        break;
    case LEAVE_RUN:
        if (back || (ok && !a->cursor)) enter(a,a->previous);
        else if (ok) {
            a->choosing=0;
            enter(a,a->destination);
        }
        break;
    case RESULTS:
        if (back || (ok && a->cursor==2)) leave(a,TITLE);
        else if (ok) {
            play(a,S_CONFIRM);
            if (a->cursor==1) { leave(a,SELECT); break; }
            if (a->mode==ARCADE && a->bout.result==0) {
                if (a->leg+1<KF_LADDER) ++a->leg;
                else { kf_start(a,ARCADE,a->pick[0],0,0); break; }
            }
            start_game(a);
        }
        break;
    case OPTIONS:
        options(a,dx,ok,back);
        break;
    case GUIDE:
        if (back || (tap&HELP) || (ok && a->page==2)) {
            enter(a,a->previous);
            play(a,S_BACK);
        } else a->page=cycle(a->page+(ok ? 1 : dx ? dx : dy),3);
        break;
    case RECORDS:
        if (ok || back) menu_back(a);
        break;
    case ARENA: case DEMO: case SCREEN_COUNT: break;
    }
}
