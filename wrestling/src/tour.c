#include "tour.h"
#include "rules.h"

#include <limits.h>

const char *const game_modes[]={"Championship","Exhibition","Two players","Practice"};
const char *const difficulties[]={"Rookie","Pro","Legend"};
const char *const dummies[]={"Stand","Guard","Reverse","Spar","Coach"};
const char *const labels[]={"CPU skill","Match clock","Music","Sound","Motion","Hints"};
const int choices[]={3,3,11,11,2,2};
const int seconds[]={60,120,180};

static void enter(kw_game *g,kw_screen screen)
{
    g->screen=screen;
    g->menu_delay=screen==FACEOFF || screen==RESULT || screen==REPLACE_TOUR?KF_MENU_DELAY:0;
    g->age=g->idle=0;
    g->cursor=screen==TITLE?g->menu:0;
}

static int wrap(int value,int count)
{
    return (value+count)%count;
}

static void play(kw_game *g,kw_cue cue)
{
    g->sounds|=1u<<cue;
}

void kw_init(kw_game *g,uint32_t seed)
{
    *g=(kw_game){.seed=seed,.pick={0,4},.rank=-1,.save={.setting={1,1,6,8,1,1}}};
    kilix_score_table_init(&g->save.records,KW_SCORES);
    enter(g,TITLE);
}

bool kw_champion(const kw_game *g)
{
    return g->mode==TOUR && g->match.winner==0 && g->run.leg==TOUR_STOPS-1;
}

int kw_menu_size(const kw_game *g)
{
    switch(g->screen) {
    case TITLE: return CHOICES;
    case PAUSED: return 5;
    case REPLACE_TOUR: return 2;
    case RESULT: case CONTINUE_TOUR: return 3;
    case OPTIONS: return SETTINGS+1;
    default: return 0;
    }
}

const char *kw_menu_label(const kw_game *g,int item)
{
    static const char *const more[]={"How to play","Trophy room","Settings","Exit"};
    static const char *const resume[]={"Resume tour","New tour","Main menu"};
    static const char *const pause[]={"Resume","How to play","Settings","Restart match","Main menu"};
    if (item<0 || item>=kw_menu_size(g)) return "";
    switch(g->screen) {
    case TITLE: return item<MODES?game_modes[item]:more[item-MODES];
    case REPLACE_TOUR: return item?"New tour":"Keep tour";
    case PAUSED:
        if (item==3 && g->settled) return "View results";
        if (g->mode==TOUR && g->match.phase==LIVE) {
            if (item==3) return "Restart (-10%)";
            if (item==4) return "Main menu (-10%)";
        }
        return pause[item];
    case CONTINUE_TOUR: return resume[item];
    case RESULT:
        if (item==2) return "Main menu";
        if (item==1) return "Change wrestlers";
        if (g->mode!=TOUR) return "Rematch";
        if (g->match.winner!=0) return "Try again";
        return kw_champion(g)?"New tour":"Next challenger";
    case OPTIONS: return item==SETTINGS?"Back":labels[item];
    default: return "";
    }
}

kw_rect kw_tile(kw_screen screen,int index)
{
    switch(screen) {
    case TITLE: return (kw_rect){44,210+35*index,313,33};
    case CONTINUE_TOUR: case REPLACE_TOUR: return (kw_rect){334,263+49*index,292,42};
    case PAUSED: return (kw_rect){323,183+45*index,314,39};
    case OPTIONS: return (kw_rect){188,112+49*index,584,43};
    case RESULT: return (kw_rect){532,321+49*index,337,41};
    case PICK: return (kw_rect){274+83*(index%5),105+83*(index/5),78,78};
    case VENUE: return (kw_rect){67,93+96*index,508,88};
    default: return (kw_rect){0};
    }
}

int kw_final(int id)
{
    return id/KF_CREW*KF_CREW+(id%KF_CREW==4?0:4);
}

static void bout(kw_game *g)
{
    g->settled=false;
    kw_rules rule=g->mode==TOUR || g->mode==PRACTICE?STANDARD:g->rule;
    if (g->mode==TOUR) {
        g->pick[0]=g->run.hero;
        g->pick[1]=g->run.route[g->run.leg];
        g->stage=g->pick[1]/KF_CREW;
    }
    kw_init_match(&g->match,g->pick[0],g->pick[1],g->stage,rule,
                  seconds[g->save.setting[CLOCK]],g->mode==PRACTICE,kf_random(&g->seed));
    if (g->mode==PRACTICE && g->dummy==COACH) {
        kw_match *m=&g->match;
        m->p[0].pos=point(-41,0);
        m->p[1].pos=point(41,0);
        if (g->drill==KICK_OUT_DRILL) kw_action(&m->p[0],DOWNED,120);
        g->coach_wait=0;
        g->coach_pass=false;
    }
    enter(g,g->mode==PRACTICE?RING:FACEOFF);
}

void kw_start(kw_game *g,kw_mode mode,int a,int b,int stage)
{
    g->mode=mode;
    g->wins[0]=g->wins[1]=g->earned=0;
    g->pick[0]=kf_clamp(a,0,KF_COUNT-1);
    g->pick[1]=kf_clamp(b,0,KF_COUNT-1);
    g->stage=kf_clamp(stage,0,KW_STAGES-1);
    g->rank=-1;
    g->boxes=false;
    g->dummy=STAND;
    g->drill=g->solved=0;
    if (mode==TOUR) {
        int id=g->pick[0],home=id/KF_CREW;
        kw_run *r=&g->run;
        *r=(kw_run){.hero=id,.difficulty=g->save.setting[SKILL]};
        /* Open qualifier at home, then take on each visiting champion.
         * Return home for a derby against the rival (or home captain). */
        r->route[0]=home*KF_CREW+1+(int)(kf_random(&g->seed)%3u);
        if (r->route[0]==id) r->route[0]=home*KF_CREW;
        for (int j=1;j<4;++j) r->route[j]=(home+j)%4*KF_CREW+4;
        for (int j=3;j>1;--j) {
            int at=1+(int)(kf_random(&g->seed)%(unsigned)j);
            int other=r->route[at];
            r->route[at]=r->route[j];
            r->route[j]=other;
        }
        r->route[TOUR_STOPS-1]=kw_final(id);
    }
    bout(g);
}

void kw_demo(kw_game *g)
{
    int a=(int)(kf_random(&g->seed)%KF_COUNT);
    int b=kw_final(a);
    kw_init_match(&g->match,a,b,b/KF_CREW,STANDARD,120,false,kf_random(&g->seed));
    g->boxes=false;
    enter(g,DEMO);
}

static void add(unsigned *field,unsigned count)
{
    *field=count>UINT_MAX-*field?UINT_MAX:*field+count;
}

static void retry(kw_run *r)
{
    r->continues=kf_clamp(r->continues+1,0,9999);
    r->score=r->score*9/10;
}

static void verdict(kw_game *g)
{
    kw_match *m=&g->match;
    g->settled=true;
    int w=m->winner;
    if (w>=0) ++g->wins[w];
    kw_fighter *p=&m->p[0];
    if (w==0) add(&g->save.victories,1);
    add(&g->save.pins,(unsigned)p->pins);
    add(&g->save.reversals,(unsigned)p->reversals);
    g->dirty=true;
    g->earned=0;
    if (g->mode==TOUR) {
        kw_run *r=&g->run;
        if (w==0) {
            int base=1150+kw_stamina(p)*9+90*kf_clamp(p->reversals,0,8)+
                     80*kf_clamp(p->throws,0,10)+140*kf_clamp(p->dives,0,4);
            if (m->reason==PINFALL || m->reason==TAP_OUT) base+=500;
            g->earned=base*(3+r->difficulty)/4;
            r->score+=g->earned;
            if (kw_champion(g)) {
                g->rank=kilix_score_table_insert(&g->save.records,kf_cast[r->hero].id,
                    (uint64_t)r->score,(uint32_t)r->hero,(uint32_t)r->difficulty);
                g->save.clears|=1u<<r->hero;
                g->save.active=false;
            } else {
                g->save.resume=*r;
                ++g->save.resume.leg;
                g->save.active=true;
            }
        } else {
            if (w==1) retry(r);
            g->save.active=true;
            g->save.resume=*r;
        }
    }
}

static void back(kw_game *g,kw_screen screen)
{
    enter(g,screen);
    play(g,CANCEL);
}

static void help(kw_game *g,kw_screen previous)
{
    g->previous=previous;
    g->page=0;
    enter(g,GUIDE);
    play(g,ACCEPT);
}

static void pick(kw_game *g,int dx,int dy,bool ok,bool cancel)
{
    if (cancel) {
        if (g->choosing) { g->choosing=0; play(g,CANCEL); }
        else back(g,TITLE);
        return;
    }
    int *id=&g->pick[g->choosing];
    *id=wrap(*id/KF_CREW+dy,KF_WORLDS)*KF_CREW+wrap(*id%KF_CREW+dx,KF_CREW);
    if (!ok) return;
    play(g,ACCEPT);
    if (g->mode==TOUR) kw_start(g,TOUR,*id,0,0);
    else if (!g->choosing) g->choosing=1;
    else {
        g->stage=g->pick[0]/KF_CREW;
        enter(g,VENUE);
    }
}

static void start_picking(kw_game *g)
{
    g->choosing=0;
    enter(g,PICK);
}

static void change_wrestler(kw_game *g)
{
    if (g->mode==TOUR && g->save.active) {
        g->previous=g->screen;
        enter(g,REPLACE_TOUR);
    } else start_picking(g);
}

static void options(kw_game *g,int dx,bool ok,bool cancel)
{
    int i=g->cursor;
    if (cancel || (i==SETTINGS && ok)) { back(g,g->previous); return; }
    if (i>=SETTINGS || !(dx || ok)) return;
    int value=g->save.setting[i]+(ok?1:dx);
    if ((i==MUSIC || i==EFFECTS) && !ok)
        g->save.setting[i]=kf_clamp(value,0,choices[i]-1);
    else g->save.setting[i]=wrap(value,choices[i]);
    g->dirty=true;
    play(g,NAV);
}

static void next_drill(kw_game *g)
{
    g->drill=g->dummy==COACH?KICK_OUT_DRILL:0;
    while (g->drill<DRILLS && (g->solved&(1<<g->drill))) ++g->drill;
}

static void change_partner(kw_game *g,kw_dummy partner)
{
    bool coaching=g->dummy==COACH || partner==COACH;
    g->dummy=partner;
    if (coaching) {
        next_drill(g);
        if (partner==COACH && g->drill==DRILLS) g->drill=KICK_OUT_DRILL;
        bout(g);
    }
    play(g,NAV);
}

/* Set up the same pin, power bomb and chop used in live matches. The
 * player must supply the answer through the normal input and timing code. */
static void coach(kw_game *g,kf_keys keys[2])
{
    const kw_match *m=&g->match;
    unsigned answer=g->drill==KICK_OUT_DRILL?HAND:GUARD;
    keys[0].tap&=answer;
    keys[0].held&=answer;
    keys[1]=(kf_keys){0};
    if (g->coach_wait) { keys[0]=(kf_keys){0}; return; }
    if (g->drill==KICK_OUT_DRILL && m->pair.kind!=COVER) keys[0]=(kf_keys){0};
    if (m->tick==60) keys[1].tap=g->drill==GUARD_DRILL?HAND:FOOT;
    if (m->pair.kind==CLINCH && m->pair.age==24) keys[1]=(kf_keys){DOWN,FOOT};
}

static void feedback(kw_game *g)
{
    kw_match *m=&g->match;
    if (g->coach_wait) {
        if (--g->coach_wait) return;
        if (g->coach_pass) {
            if (++g->drill==DRILLS) {
                change_partner(g,STAND);
                kw_call(&g->match,"Defense complete",76,0x58ffac);
                return;
            }
        }
        bout(g);
        return;
    }
    const kw_fighter *p=&m->p[0];
    bool passed=g->drill==KICK_OUT_DRILL?p->escapes>0:
                g->drill==REVERSAL_DRILL?p->reversals>0:
                (m->sounds&((1u<<SHIELD)|(1u<<COUNTER)))!=0;
    if (passed) {
        g->coach_pass=true;
        g->solved|=1<<g->drill;
        play(g,HYPE);
        kw_call(m,"Good defense",48,0x58ffac);
        g->coach_wait=48;
    } else if (m->p[1].pins || m->p[1].hits || m->tick>280) {
        kw_call(m,"Try again",56,0xffca46);
        g->coach_wait=56;
    }
}

static void drills(kw_game *g)
{
    const kw_match *m=&g->match;
    const kw_fighter *p=&m->p[0];
    int solved=g->solved;
    if (p->state==WALK && (p->pos.y>32*U || p->pos.y< -32*U)) solved|=1;
    if (p->throws) solved|=2;
    if (m->p[1].state==WHIPPED) solved|=4;
    if (p->specials) solved|=8;
    if (p->pins) solved|=16;
    if (p->dives) solved|=32;
    if (p->submissions) solved|=64;
    if (g->solved!=solved) {
        g->solved=solved;
        play(g,HYPE);
        next_drill(g);
    }
}

static void ringside(kw_game *g,const kf_keys input[2],unsigned tap)
{
    kw_match *m=&g->match;
    bool demo=g->screen==DEMO;
    kf_keys keys[2]={input[0],input[1]};
    if (demo) {
        if (tap) { back(g,TITLE); return; }
        for (int i=0;i<2;++i) keys[i]=kw_cpu(m,i,1);
    } else if (tap&(BACK|PAUSE|HELP)) {
        if (tap&HELP) help(g,PAUSED);
        else { enter(g,PAUSED); play(g,CANCEL); }
        return;
    } else if (g->mode==PRACTICE) {
        if (tap&RESET) { bout(g); play(g,ACCEPT); return; }
        if (tap&BOXES) g->boxes=!g->boxes;
        if (tap&OK) {
            change_partner(g,g->dummy==COACH?STAND:COACH);
            return;
        }
        if (tap&MODE) change_partner(g,(kw_dummy)(((int)g->dummy+1)%DUMMIES));
        switch(g->dummy) {
        case STAND: keys[1]=(kf_keys){0}; break;
        case DEFEND: keys[1]=(kf_keys){GUARD,0}; break;
        case REVERSE:
            keys[1]=(kf_keys){0,kw_can_reverse(&m->pair)?GUARD:0};
            break;
        case SPAR: keys[1]=kw_cpu(m,1,g->save.setting[SKILL]); break;
        case COACH: coach(g,keys); break;
        default: break;
        }
    } else if (g->mode!=LOCAL) {
        int d=g->save.setting[SKILL];
        if (g->mode==TOUR) {
            d=g->run.difficulty;
            if (g->run.leg==0 && d>0) --d;
        }
        keys[1]=kw_cpu(m,1,d);
    }
    g->last[0]=keys[0];
    g->last[1]=keys[1];
    bool opening=m->phase==INTRO;
    kw_step_match(m,keys);
    if (!demo && g->mode==TOUR && opening && m->phase==LIVE) {
        /* If play stops after the bell, resume with exactly one retry.
         * The live run is untouched. A verdict replaces this checkpoint. */
        g->save.resume=g->run;
        retry(&g->save.resume);
        g->save.active=g->dirty=true;
    }
    if (g->mode==PRACTICE && !demo) {
        if (g->dummy==COACH) feedback(g);
        else drills(g);
    }
    g->sounds|=m->sounds;
    if (!demo && !g->settled && !m->next_fall &&
        (m->phase==VERDICT || m->phase==COMPLETE)) verdict(g);
    if (m->phase==COMPLETE) enter(g,demo?TITLE:RESULT);
}

void kw_step(kw_game *g,const kf_keys keys[2])
{
    ++g->tick;
    g->age=kf_clamp(g->age+1,0,10000000);
    g->sounds=0;
    unsigned tap=kf_menu_taps(keys,&g->menu_delay);
    if (tap&QUIT) { g->quit=true; return; }
    if (g->screen==RING || g->screen==DEMO) { ringside(g,keys,tap); return; }
    int dx=!!(tap&RIGHT)-!!(tap&LEFT),dy=!!(tap&DOWN)-!!(tap&UP);
    bool ok=(tap&(OK|HAND))!=0,cancel=(tap&(BACK|FOOT))!=0;
    if (dx || dy) play(g,NAV);
    int count=kw_menu_size(g);
    if (count) g->cursor=wrap(g->cursor+dy,count);
    int c=g->cursor;
    if (ok) play(g,ACCEPT);
    switch(g->screen) {
    case TITLE:
        if (tap) g->idle=0;
        if (tap&HELP) { help(g,TITLE); break; }
        if (cancel) break;
        if (ok) {
            g->menu=c;
            if (c<MODES) {
                g->mode=(kw_mode)c;
                if (c==TOUR && g->save.active) enter(g,CONTINUE_TOUR);
                else start_picking(g);
            } else if (c==INSTRUCTIONS) help(g,TITLE);
            else if (c==SHOWCASE) enter(g,TROPHIES);
            else if (c==PREFS) { g->previous=TITLE; enter(g,OPTIONS); }
            else g->quit=true;
        } else if (++g->idle>=DEMO_TICKS) kw_demo(g);
        break;
    case CONTINUE_TOUR:
        if (cancel || (ok && c==2)) back(g,TITLE);
        else if (ok && c==1) change_wrestler(g);
        else if (ok) {
            g->run=g->save.resume;
            g->wins[0]=g->run.leg;
            g->wins[1]=g->run.continues;
            g->rank=-1;
            g->boxes=false;
            bout(g);
        }
        break;
    case REPLACE_TOUR:
        if (cancel || (ok && !c)) back(g,g->previous);
        else if (ok) start_picking(g);
        break;
    case PICK: pick(g,dx,dy,ok,cancel); break;
    case VENUE:
        if (cancel) { back(g,PICK); break; }
        g->stage=wrap(g->stage+dy,KW_STAGES);
        if (g->mode!=PRACTICE) g->rule=(kw_rules)wrap((int)g->rule+dx,RULES);
        if (ok) kw_start(g,g->mode,g->pick[0],g->pick[1],g->stage);
        break;
    case FACEOFF:
        if (cancel) back(g,TITLE);
        else if (ok || g->age>=137) enter(g,RING);
        break;
    case PAUSED:
        if (cancel || (tap&PAUSE) || (ok && !c)) enter(g,RING);
        else if (tap&HELP || (ok && c==1)) help(g,PAUSED);
        else if (ok && c==2) { g->previous=PAUSED; enter(g,OPTIONS); }
        else if (ok && c==3) {
            if (g->settled) enter(g,RESULT);
            else {
                if (g->mode==TOUR && g->match.phase==LIVE) g->run=g->save.resume;
                bout(g);
            }
        }
        else if (ok) back(g,TITLE);
        break;
    case RESULT:
        if (cancel || (ok && c==2)) back(g,TITLE);
        else if (ok && c==1) change_wrestler(g);
        else if (ok) {
            if (kw_champion(g)) kw_start(g,TOUR,g->pick[0],0,0);
            else {
                if (g->mode==TOUR) g->run=g->save.resume;
                bout(g);
            }
        }
        break;
    case GUIDE:
        if (cancel || tap&HELP || (ok && g->page==GUIDE_PAGES-1)) back(g,g->previous);
        else g->page=wrap(g->page+(ok?1:dx?dx:dy),GUIDE_PAGES);
        break;
    case TROPHIES: if (ok || cancel) back(g,TITLE); break;
    case OPTIONS: options(g,dx,ok,cancel); break;
    case RING: case DEMO: case SCREENS: break;
    }
}

static void pointer(kw_game *g,kf_input *in,kf_keys *keys)
{
    int x=in->mouse_x,y=in->mouse_y;
    int n=g->screen==PICK?KF_COUNT:g->screen==VENUE?KW_STAGES:kw_menu_size(g);
    g->idle=0;
    if (g->screen==VENUE && in->mouse_click && g->mode!=PRACTICE &&
        x>=615 && x<903 && y>=304 && y<388) {
        keys->tap|=x<756?LEFT:RIGHT;
        return;
    }
    for (int i=0;i<n;++i) {
        kw_rect r=kw_tile(g->screen,i);
        if (x<r.x || x>=r.x+r.w || y<r.y || y>=r.y+r.h) continue;
        if (g->screen==PICK) g->pick[g->choosing]=i;
        else if (g->screen==VENUE) g->stage=i;
        else g->cursor=i;
        if (in->mouse_click) {
            if (g->screen==OPTIONS && i<SETTINGS) keys->tap|=x<641?LEFT:RIGHT;
            else keys->tap|=OK;
        }
        return;
    }
    if (in->mouse_click && (g->screen==GUIDE || g->screen==FACEOFF ||
        g->screen==DEMO || g->screen==TROPHIES)) keys->tap|=OK;
}

void kw_input_step(kf_input *in,kw_game *g)
{
    kf_keys keys[2];
    kf_input_read(in,keys,g->screen==RING,g->screen==PAUSED,g->mode==LOCAL);
    kf_input_layout(in,g->layout,g->mode==LOCAL);
    if (in->mouse_click || in->mouse_move) pointer(g,in,&keys[0]);
    in->mouse_move=in->mouse_click=false;
    kw_step(g,keys);
}
