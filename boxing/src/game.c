#include "game.h"

#include <limits.h>
#include <stdlib.h>

const char *const kb_home[]={"Championship","Exhibition","Two players","Training gym",
                             "How to box","Records","Options","Exit"};
const char *const kb_pause[]={"Resume","Restart","How to box","Main menu"};
const char *const kb_settings[]={"CPU level","Rounds","Round length","Punch cues",
                                 "Screen motion","Music","Effects"};
const int kb_choices[]={3,3,3,2,2,11,11};
const int kb_seconds[]={30,45,60};
const char *const kb_levels[]={"Rookie","Club","Pro","Club+"};
const char *const kb_breaks[]={"Recover extra health","Refill stamina and recover faster",
                               "Gain 40 power and stronger counters"};

static void cue(kb_game *g,kb_cue id)
{
    g->sounds|=1u<<id;
}

void kb_open(kb_game *g,kb_screen screen,int choice)
{
    g->screen=screen;
    g->choice=choice;
    g->age=g->idle=g->resume_ticks=0;
    g->menu_delay=screen==CARD?KF_MENU_DELAY:0;
}

void kb_init(kb_game *g,uint32_t seed)
{
    *g=(kb_game){.rng=seed?seed:KB_SEED,.fighter={0,5},
                 .save={.setting={1,1,0,1,1,6,8}}};
}

int kb_final(int id)
{
    int world=id/KF_CREW;
    if (id%KF_CREW==4) world=(world+1)%KF_WORLDS;
    return 5*world+4;
}

int kb_circuit_stage(int leg)
{
    const int order[KB_PATH]={0,1,2,1,2,3};
    return order[leg];
}

static void camp(kb_game *g)
{
    kb_tour *t=&g->save.tour;
    g->fighter[0]=t->hero;
    g->fighter[1]=t->rivals[t->leg];
    g->venue=kb_circuit_stage(t->leg);
    g->mode=CIRCUIT;
    g->camp_gym=false;
    g->level=t->difficulty;
    g->rounds=3;
    g->length=0;
    kb_open(g,CAMP,0);
}

void kb_book(kb_game *g,int id)
{
    kb_tour *t=&g->save.tour;
    *t=(kb_tour){.hero=id,.difficulty=g->save.setting[LEVEL]};
    int last=kb_final(id);
    unsigned used=(1u<<id)|(1u<<last);
    for (int leg=0;leg<KB_PATH-1;leg++) {
        int candidates[KF_COUNT],n=0;
        for (int j=0;j<KF_COUNT;j++) {
            bool rival=j%KF_CREW==4;
            if (!(used&(1u<<j)) && rival==(leg>=3)) candidates[n++]=j;
        }
        int opp=candidates[kf_random(&g->rng)%(unsigned)n];
        used|=1u<<opp;
        t->rivals[leg]=opp;
    }
    t->rivals[KB_PATH-1]=last;
    g->save.active=g->dirty=true;
    camp(g);
}

int kb_difficulty(const kb_game *g)
{
    if (g->mode!=CIRCUIT) return g->level;
    const kb_tour *t=&g->save.tour;
    if (t->leg==KB_PATH-1 && t->difficulty==1) return KB_TITLE;
    return kf_clamp(t->difficulty-(t->leg<2),0,2);
}

void kb_fight(kb_game *g)
{
    kb_match *m=&g->match;
    bool school=g->mode==PRACTICE && g->lesson==SCHOOL;
    if (school) kb_lesson_start(g,g->school.index==KB_CLASSES?0:g->school.index);
    else kb_start(m,g->fighter[0],g->fighter[1],g->rounds,kb_seconds[g->length],
                  kf_random(&g->rng));
    m->level=kb_difficulty(g);
    if (g->mode==CIRCUIT) kb_apply_camp(m->p,g->save.tour.warmup);
    if (g->mode==PRACTICE && !school) {
        m->spar=true;
        m->phase=LIVE;
        m->p[0].power=KB_POWER;
        m->p[0].x=370;
        m->p[1].x=590;
    }
    g->replay.next=g->replay.seen=g->replay.best=0;
    g->replay.count=g->replay.tail=0;
    g->champion=g->pending_loss=false;
    kb_open(g,ARENA,0);
}

void kb_demo(kb_game *g)
{
    g->mode=ATTRACT;
    g->fighter[0]=(int)(kf_random(&g->rng)%KF_COUNT);
    g->fighter[1]=(g->fighter[0]+1+(int)(kf_random(&g->rng)%(KF_COUNT-1)))%KF_COUNT;
    g->level=1;
    g->venue=(int)(kf_random(&g->rng)%KF_WORLDS);
    g->rounds=1;
    g->length=0;
    kb_fight(g);
}

void kb_begin_drill(kb_game *g,kb_lesson lesson)
{
    if (lesson>=SPARRING) return;
    g->lesson=lesson;
    g->best_before=g->save.high[lesson];
    kb_train(&g->gym,lesson,kf_random(&g->rng));
    kb_open(g,TRAIN,0);
}

static void home(kb_game *g)
{
    g->camp_gym=g->pending_loss=false;
    kb_open(g,HOME,g->home);
}

static void help(kb_game *g)
{
    g->page=0;
    g->guide_from=g->screen;
    g->saved_choice=g->choice;
    kb_open(g,GUIDE,0);
}

static void start(kb_game *g,kb_mode mode)
{
    g->mode=mode;
    g->side=0;
    g->venue=0;
    g->dummy=0;
    g->ranges=false;
    g->level=g->save.setting[LEVEL];
    g->rounds=1+2*g->save.setting[ROUNDS];
    g->length=g->save.setting[LENGTH];
    g->fighter[0]=0;
    g->fighter[1]=5;
    if (mode==CIRCUIT && g->save.active) kb_open(g,RESUME,0);
    else if (mode==PRACTICE) kb_open(g,GYM,SCHOOL);
    else kb_open(g,PICK,0);
}

static int cycle(int value,int delta,int count)
{
    return (value+delta+count)%count;
}

static void select_boxer(kb_game *g,int dx,int dy,bool confirm,bool back)
{
    if (back) {
        if (g->mode==PRACTICE) kb_open(g,GYM,SPARRING);
        else if (g->side) {
            g->side=0;
            kb_open(g,PICK,g->fighter[0]);
        } else if (g->mode==CIRCUIT && g->save.active) kb_open(g,RESUME,0);
        else home(g);
        return;
    }
    g->choice=cycle(g->choice/KF_CREW,dy,KF_WORLDS)*KF_CREW+
              cycle(g->choice%KF_CREW,dx,KF_CREW);
    g->fighter[g->side]=g->choice;
    if (!confirm) return;
    if (g->mode==CIRCUIT) kb_book(g,g->fighter[0]);
    else if (!g->side) {
        g->side=1;
        kb_open(g,PICK,g->fighter[1]);
    } else if (g->mode==PRACTICE) kb_fight(g);
    else kb_open(g,SETUP,0);
}

static void setup(kb_game *g,int delta,bool confirm,bool back)
{
    if (back) {
        kb_open(g,PICK,g->fighter[1]);
        return;
    }
    if (confirm && !g->choice) { kb_fight(g); return; }
    if (confirm) delta=1;
    switch (g->choice) {
    case 1: g->venue=cycle(g->venue,delta,KF_WORLDS); break;
    case 2: g->rounds=1+2*cycle(g->rounds/2,delta,3); break;
    case 3: g->length=cycle(g->length,delta,3); break;
    case 4: g->level=cycle(g->level,delta,3); break;
    default: break;
    }
}

static void record_result(kb_game *g)
{
    kb_match *m=&g->match;
    if (g->mode==LOCAL) return;
    kb_save *s=&g->save;
    /* Replace the opening-bell forfeit with the actual outcome exactly once. */
    if (g->pending_loss) {
        --s->losses;
        g->pending_loss=false;
    }
    bool won=m->winner==0;
    uint32_t *stat=won?&s->wins:m->winner<0?&s->draws:&s->losses;
    if (*stat<UINT32_MAX) ++*stat;
    bool ko=won && m->verdict!=DECISION;
    if (ko && s->knockouts<UINT32_MAX) s->knockouts++;
    g->dirty=true;
    if (g->mode!=CIRCUIT || !won) return;
    kb_tour *t=&s->tour;
    t->kos+=ko;
    t->warmup=0;
    if (t->leg==KB_PATH-1) {
        s->clears|=1u<<t->hero;
        s->active=false;
        g->champion=true;
    } else ++t->leg;
}

const char *kb_again(const kb_game *g)
{
    if (g->mode!=CIRCUIT) return "Rematch";
    if (g->champion) return "Accept belt";
    return g->match.winner==0?"Next bout":"Retry bout";
}

static void arena(kb_game *g,kf_keys a,kf_keys b)
{
    kb_match *m=&g->match;
    if (g->mode==ATTRACT) {
        if (a.tap || b.tap || m->phase==FINISHED) { home(g); return; }
        a=kb_cpu(m,0,m->level);
    }
    if (m->phase==FINISHED) {
        /* Let the final impact settle without running another live tick. */
        ++m->phase_time;
        m->age=(m->age+1)%360000;
        if (m->shake) --m->shake;
        for (int i=0;i<2;i++) if (m->fx[i].time) --m->fx[i].time;
        kb_capture(g);
        if (m->phase_time>=109 || (m->phase_time>26 && ((a.tap|b.tap)&(HAND|OK|BACK)))) {
            kb_open(g,CARD,0);
            if (m->winner==0) cue(g,VICTORY);
        }
        return;
    }
    if (g->mode==PRACTICE) {
        if (g->lesson==SCHOOL) { kb_school_step(g,a); return; }
        if (a.tap&RESET) { kb_fight(g); return; }
        if (a.tap&MODE) {
            g->dummy=cycle(g->dummy,1,KB_DUMMIES);
            m->p[1].brain=(kb_brain){.seed=m->p[1].brain.seed};
            cue(g,SELECT);
        }
        if (a.tap&BOXES) g->ranges=!g->ranges;
        b=kb_partner(m,g->dummy);
    } else if (g->mode!=LOCAL) b=kb_cpu(m,1,m->level);
    bool first_bell=g->mode==CIRCUIT && m->phase==INTRO && !m->round;
    kb_step(m,a,b);
    if (first_bell && m->phase==LIVE && g->save.losses<UINT32_MAX) {
        /* Closing or restarting an active championship bout costs one loss.
         * A legitimate win or draw removes this provisional loss. */
        ++g->save.losses;
        g->pending_loss=g->dirty=true;
    }
    g->sounds|=m->sounds;
    kb_capture(g);
    if (m->phase==FINISHED && g->mode!=ATTRACT) record_result(g);
}

static void work(kb_game *g,kf_keys k)
{
    if (k.tap&RESET) { kb_begin_drill(g,g->lesson); return; }
    kb_work(&g->gym,k);
    g->sounds|=g->gym.sounds;
    if (g->gym.time<KB_DRILL_TICKS) return;
    if (g->gym.score>g->best_before) {
        g->save.high[g->lesson]=g->gym.score;
        g->save.trainee[g->lesson]=g->fighter[0];
        g->dirty=true;
        cue(g,NEW_BEST);
    }
    int medal=kb_medal((int)g->lesson,g->gym.score);
    if (g->camp_gym && medal>g->save.tour.warmup) {
        g->save.tour.warmup=medal;
        g->dirty=true;
    }
    kb_open(g,EVALUATION,0);
}

static void gym(kb_game *g,int dx,bool confirm,bool back)
{
    if (back) {
        if (g->camp_gym) camp(g);
        else home(g);
    } else if (!g->camp_gym && dx) {
        g->fighter[0]=cycle(g->fighter[0],dx,KF_COUNT);
    } else if (confirm) {
        if (g->choice==SCHOOL) {
            g->lesson=SCHOOL;
            g->fighter[1]=g->fighter[0]==5?1:5;
            kb_fight(g);
        } else if (g->choice==SPARRING) {
            g->lesson=SPARRING;
            g->ranges=false;
            g->side=1;
            kb_open(g,PICK,g->fighter[1]);
        } else kb_begin_drill(g,(kb_lesson)g->choice);
    }
}

int kb_items(const kb_game *g)
{
    switch (g->screen) {
    case HOME: return 8;
    case RESUME: return 3;
    case PICK: case RECORDS: return KF_COUNT;
    case SETUP: return g->mode==LOCAL?4:5;
    case CAMP: return 3;
    case GYM: return g->camp_gym?KB_DRILLS:KB_GYM_ITEMS;
    case EVALUATION: return 3;
    case PAUSED: return 4;
    case CARD: return g->mode==CIRCUIT?2:3;
    case OPTIONS: return KB_SETTINGS+1;
    default: return 0;
    }
}

kb_rect kb_button(const kb_game *g,int i)
{
    switch (g->screen) {
    case HOME: return (kb_rect){40,208+36*i,314,32};
    case RESUME: return (kb_rect){282,251+55*i,396,44};
    case PICK: return (kb_rect){268+i%5*86,102+i/5*90,80,84};
    case RECORDS: return (kb_rect){93+i%10*78,132+i/10*74,69,69};
    case SETUP: return (kb_rect){280,193+51*i,400,43};
    case CAMP: return (kb_rect){291,311+48*i,378,41};
    case GYM: {
        int row=g->camp_gym?i:(i+1)%KB_GYM_ITEMS;
        return (kb_rect){48,108+(g->camp_gym?68:58)*row,363,g->camp_gym?58:50};
    }
    case EVALUATION: return (kb_rect){440,292+55*i,415,45};
    case PAUSED: return (kb_rect){312,206+51*i,336,41};
    case CARD: return (kb_rect){g->mode==CIRCUIT?216+272*i:80+272*i,436,256,44};
    case OPTIONS: return (kb_rect){211,91+50*i,538,42};
    default: return (kb_rect){0};
    }
}

kb_rect kb_treatment(int side,int index)
{
    return (kb_rect){side?516:222,211+49*index,212,40};
}

static void navigate(kb_game *g,int dx,int dy,bool confirm,bool back)
{
    if (g->screen==PICK) {
        select_boxer(g,dx,dy,confirm,back);
        return;
    }
    if (g->screen==RECORDS) {
        g->choice=10*cycle(g->choice/10,dy,2)+cycle(g->choice%10,dx,10);
        if (back) home(g);
        else if (confirm && (g->save.clears&(1u<<g->choice)))
            kb_open(g,TROPHY,g->choice);
        else if (confirm) g->sounds=1u<<CANCEL;
        return;
    }
    int count=kb_items(g);
    if (g->screen==CARD && dx) dy=dx;
    if (count && dy) g->choice=cycle(g->choice,dy,count);
    int row=g->choice;
    switch (g->screen) {
    case HOME:
        if (!confirm) break;
        g->home=row;
        switch (row) {
        case 0: start(g,CIRCUIT); break;
        case 1: start(g,EXHIBITION); break;
        case 2: start(g,LOCAL); break;
        case 3: start(g,PRACTICE); break;
        case 4: help(g); break;
        case 5: kb_open(g,RECORDS,0); break;
        case 6: kb_open(g,OPTIONS,0); break;
        case 7: g->quit=true; break;
        }
        break;
    case RESUME:
        if (back || (confirm && row==2)) home(g);
        else if (confirm && row==0) camp(g);
        else if (confirm) kb_open(g,PICK,g->fighter[0]);
        break;
    case CAMP:
        if (back || (confirm && row==2)) home(g);
        else if (confirm && !row) kb_fight(g);
        else if (confirm) {
            g->camp_gym=true;
            kb_open(g,GYM,0);
        }
        break;
    case GYM: gym(g,dx,confirm,back); break;
    case EVALUATION:
        if (back || (confirm && row==1)) kb_open(g,GYM,(int)g->lesson);
        else if (confirm && row==2) {
            if (g->camp_gym) camp(g);
            else home(g);
        } else if (confirm) kb_begin_drill(g,g->lesson);
        break;
    case SETUP: setup(g,dx,confirm,back); break;
    case PAUSED:
        if (back || (confirm && !row)) {
            kb_open(g,g->paused_from,0);
            bool timed=g->screen==TRAIN?g->gym.time>=0:
                (!g->match.spar && (g->match.phase==LIVE || g->match.phase==COUNTING));
            if (timed) g->resume_ticks=90;
        }
        else if (confirm && row==1) {
            if (g->paused_from==TRAIN) kb_begin_drill(g,g->lesson);
            else kb_fight(g);
        } else if (confirm && row==2) help(g);
        else if (confirm) {
            if (g->camp_gym) camp(g);
            else if (g->mode==PRACTICE) kb_open(g,GYM,(int)g->lesson);
            else home(g);
        }
        break;
    case CARD:
        if (back || (confirm && row==count-1)) home(g);
        else if (confirm && g->champion) kb_open(g,ENDING,0);
        else if (confirm && g->mode==CIRCUIT) camp(g);
        else if (confirm && row==1) {
            g->side=0;
            kb_open(g,PICK,g->fighter[0]);
        } else if (confirm) kb_fight(g);
        break;
    case TROPHY:
        if (back || confirm) kb_open(g,RECORDS,row);
        break;
    case ENDING:
        if (confirm || back) home(g);
        break;
    case GUIDE:
        if (back || (confirm && g->page==KB_PAGES-1))
            kb_open(g,g->guide_from,g->saved_choice);
        else g->page=cycle(g->page,confirm?1:dx?dx:dy,KB_PAGES);
        break;
    case OPTIONS:
        if (back || (confirm && row==KB_SETTINGS)) home(g);
        else if (row<KB_SETTINGS && (confirm || dx)) {
            int *value=g->save.setting+row;
            *value=cycle(*value,confirm?1:dx,kb_choices[row]);
            g->dirty=true;
        }
        break;
    case TRAIN: case ARENA: case REPLAY: break;
    case PICK: case RECORDS: break;
    }
}

void kb_update(kb_game *g,kf_keys a,kf_keys b)
{
    g->sounds=0;
    ++g->tick;
    g->age=(g->age+1)%360000;
    unsigned tap=kf_menu_taps((kf_keys[2]){a,b},&g->menu_delay);
    if (tap&QUIT) { g->quit=true; return; }
    if (g->screen==REPLAY || (g->screen==CARD && (tap&BOXES))) {
        kb_watch(g,tap);
        return;
    }
    if (g->screen==ARENA && g->mode==ATTRACT) { arena(g,a,b); return; }
    bool playing=g->screen==ARENA || g->screen==TRAIN;
    if (g->screen==ARENA && g->match.phase==FINISHED) { arena(g,a,b); return; }
    if (playing && (tap&(PAUSE|BACK|HELP))) {
        g->paused_from=g->screen;
        kb_open(g,PAUSED,0);
        if (tap&HELP) help(g);
        cue(g,CANCEL);
        return;
    }
    if (g->resume_ticks) {
        if (g->screen==TRAIN && (tap&RESET)) kb_begin_drill(g,g->lesson);
        else if (tap&(OK|HAND)) g->resume_ticks=0;
        else --g->resume_ticks;
        return;
    }
    if (g->screen==TRAIN) { work(g,a); return; }
    if (g->screen==ARENA) { arena(g,a,b); return; }
    if (g->screen==HOME) {
        if (tap) g->idle=0;
        if (++g->idle>=KB_IDLES) { g->home=g->choice; kb_demo(g); return; }
    }
    if (tap&HELP && g->screen!=GUIDE) { help(g); return; }
    bool back=(tap&(BACK|FOOT)) || ((tap&PAUSE) && g->screen==PAUSED) ||
              ((tap&HELP) && g->screen==GUIDE);
    bool confirm=!back && (tap&(HAND|OK));
    int dx=!!(tap&RIGHT)-!!(tap&LEFT),dy=!!(tap&DOWN)-!!(tap&UP);
    if (confirm) cue(g,CONFIRM);
    else if (back) cue(g,CANCEL);
    else if (dx || dy) cue(g,SELECT);
    navigate(g,dx,dy,confirm,back);
}

void kb_input(kf_input *in,kb_game *g)
{
    bool playing=g->screen==ARENA || g->screen==TRAIN;
    kf_keys k[2];
    kf_input_read(in,k,playing,g->screen==PAUSED,g->mode==LOCAL);
    kf_input_layout(in,g->layout,g->mode==LOCAL);
    if (in->mouse_click || in->mouse_move) {
        g->idle=0;
        int x=in->mouse_x,y=in->mouse_y;
        if (g->screen==ARENA && g->match.phase==CORNER && g->mode!=ATTRACT) {
            for (int side=0;side<(g->mode==LOCAL?2:1);side++) {
                if (g->match.p[side].ready) continue;
                for (int i=0;i<KB_BREAKS;i++) {
                    kb_rect r=kb_treatment(side,i);
                    if (x<r.x || y<r.y || x>=r.x+r.w || y>=r.y+r.h) continue;
                    g->match.choice[side]=i;
                    if (in->mouse_click) k[side].tap|=OK;
                }
            }
        } else if (!playing) {
            int n=kb_items(g);
            if (n==0 && in->mouse_click) k[0].tap|=OK;
            for (int i=0;i<n;i++) {
                kb_rect r=kb_button(g,i);
                if (x<r.x || y<r.y || x>=r.x+r.w || y>=r.y+r.h) continue;
                g->choice=i;
                if (in->mouse_click) {
                    if (((g->screen==OPTIONS && i<KB_SETTINGS) ||
                        (g->screen==SETUP && i>0)) && x>=r.x+r.w/2)
                        k[0].tap|=(x<r.x+r.w*3/4?LEFT:RIGHT);
                    else k[0].tap|=OK;
                }
                break;
            }
        } else if (in->mouse_click && g->mode==ATTRACT) k[0].tap|=BACK;
        in->mouse_click=in->mouse_move=false;
    }
    kb_update(g,k[0],k[1]);
}
