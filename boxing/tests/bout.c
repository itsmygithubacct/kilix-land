#include "bout.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const kf_keys none={0};

static kb_match setup(void)
{
    kb_match m;
    kb_start(&m,0,4,3,30,KB_SEED);
    kb_step(&m,(kf_keys){0,OK},none);
    assert(m.phase==LIVE && m.sounds==(1u<<ROUND_BELL));
    m.p[0].x=390;
    m.p[1].x=570;
    return m;
}

static void attack(kb_match *m,kf_keys k,kf_keys d)
{
    kb_step(m,k,d);
    kb_move move=kb_command(k);
    assert(m->p[0].move==move);
    for (int i=0;i<kb_shots[move].time.startup;i++) kb_step(m,none,d);
}

static void test_gloves(void)
{
    const kf_keys keys[KB_MOVES]={{0},{0,HAND},{0,FOOT},{0,ART},{DOWN,HAND},
                                  {UP,ART},{GUARD,ART}};
    for (kb_move a=STRAIGHT;a<KB_MOVES;a++) {
        kb_match m=setup();
        assert(kb_command(keys[a])==a);
        m.p[0].power=KB_POWER;
        attack(&m,keys[a],none);
        assert(m.p[1].hp<m.p[1].max_hp && m.p[0].connected);
        assert(kb_pose(m.p,0)==kb_shots[kb_kind(m.p)].pose);
        assert(m.p[0].gas==KB_GAS-kb_shots[a].cost);
        if (a==SPECIAL) assert(!m.p[0].power);
        int hp=m.p[1].hp;
        for (int t=0;t<55;t++) kb_step(&m,none,none);
        assert(m.p[1].hp==hp && !m.p[1].stun);
        assert(kb_totals(&m,0).landed==1 && kb_totals(&m,0).thrown==1);
        kb_match far=setup();
        far.p[1].x=800;
        far.p[0].power=KB_POWER;
        attack(&far,keys[a],none);
        assert(far.p[1].hp==far.p[1].max_hp);
        for (int medal=1;medal<=3;++medal) {
            static const int power[]={0,25,55,KB_POWER};
            kb_match trained=setup();
            kb_apply_camp(trained.p,medal);
            assert(trained.p->power==power[medal] && !trained.p[1].camp);
            if (a==SPECIAL) trained.p->power=KB_POWER;
            attack(&trained,keys[a],none);
            assert(trained.p->gas==KB_GAS-kb_shots[a].cost*(100-4*medal)/100);
        }
    }
    kb_match m=setup();
    m.p[0].power=KB_POWER-1;
    kb_step(&m,keys[SPECIAL],none);
    assert(!m.p[0].move && m.p[0].power==KB_POWER-1);
    assert(m.p[0].notice_time && !strcmp(kb_notice(&m.p[0]),"Need full power"));
    m.p[0].gas=20;
    kb_step(&m,keys[REAR],none);
    assert(m.p[0].notice==EXHAUSTED && !m.p[0].move);
    puts("PASS five punches, signature, range, whiffs and stamina costs");
}

static void test_trades(void)
{
    for (int id=0;id<KF_COUNT;id++) {
        kb_match m[2];
        for (int side=0;side<2;side++) {
            kb_start(m+side,id,id,3,30,KB_SEED);
            kb_stats *stats=m[side].cards[0].stats;
            for (int t=0;t<600 && stats[side].landed<3;t++) {
                unsigned jab=t%22==0?HAND:0;
                kf_keys a={RIGHT,!stats[0].landed || side==0?jab:0};
                kf_keys b={LEFT,!stats[1].landed || side==1?jab:0};
                kb_step(m+side,a,b);
                if (stats[side].landed==1 && m[side].sounds&(1u<<LIGHT_HIT)) {
                    kb_boxer *p=m[side].p;
                    assert(stats[1-side].landed==1 && p[0].hp==p[1].hp);
                    assert(p[0].combo==1 && p[1].combo==1 && p[0].link==p[1].link);
                    assert(p[0].gas==p[1].gas && p[0].power==p[1].power);
                    assert(p[0].stun==p[1].stun && p[0].notice==p[1].notice);
                    assert(m[side].fx[0].distance==m[side].fx[1].distance);
                }
            }
            assert(stats[side].landed==3 && stats[1-side].landed==1);
        }
        for (int side=0;side<2;side++) {
            kb_boxer *a=&m[0].p[side],*b=&m[1].p[1-side];
            assert(a->hp==b->hp && a->power==b->power && a->gas==b->gas);
            assert(a->combo==b->combo && a->link==b->link && a->peak==b->peak);
            assert(m[0].cards[0].stats[side].damage==m[1].cards[0].stats[1-side].damage);
        }
    }
    puts("PASS mirrored trades and follow-up stamina, damage and streaks for all boxers");
}

static void test_defense(void)
{
    const kf_keys high={GUARD,0},low={GUARD|DOWN,0},duck={DOWN,0},jab={0,HAND};
    kb_match m=setup();
    attack(&m,jab,high);
    assert(m.p[1].hp==m.p[1].max_hp && m.p[1].gas<KB_GAS);
    m=setup();
    attack(&m,(kf_keys){DOWN,FOOT},high);
    assert(m.p[1].hp<m.p[1].max_hp && m.p[1].gas<=800);
    m=setup();
    attack(&m,(kf_keys){DOWN,FOOT},low);
    assert(m.p[1].hp==m.p[1].max_hp);
    m=setup();
    attack(&m,jab,duck);
    assert(m.p[1].counter && m.p[1].hp==m.p[1].max_hp);
    m=setup();
    attack(&m,(kf_keys){UP,ART},duck);
    assert(m.p[1].hp<m.p[1].max_hp);
    m=setup();
    kb_step(&m,jab,none);
    while (m.p[0].elapsed<4) kb_step(&m,none,none);
    kb_step(&m,none,high);
    assert(m.p[1].counter && m.p[1].notice==CLEAN_BLOCK);
    kb_step(&m,none,jab);
    for (int i=0;i<11;i++) kb_step(&m,none,none);
    assert(kb_totals(&m,1).counters==1 && m.p[0].hp<m.p[0].max_hp);
    m=setup();
    kb_step(&m,jab,(kf_keys){UP,UP});
    for (int i=0;i<6;i++) kb_step(&m,none,none);
    assert(m.p[1].counter && m.p[1].lean);
    m=setup();
    m.p[1].gas=40;
    m.p[1].rest=30;
    attack(&m,(kf_keys){0,ART},high);
    assert(!m.p[1].gas && m.p[1].notice==BROKEN);
    puts("PASS high and low defense, slips, parries, counters and guard fatigue");
}

static void test_timing(void)
{
    kb_match m=setup();
    attack(&m,(kf_keys){0,HAND},none);
    assert(m.freeze);
    kb_step(&m,(kf_keys){0,FOOT},none);
    assert(m.p[0].queue.count==1);
    for (int t=0;t<30 && !m.p[0].connected;t++) kb_step(&m,none,none);
    for (int t=0;t<26;t++) kb_step(&m,none,none);
    assert(kb_totals(&m,0).landed==2 && m.p[0].peak==2);
    m=setup();
    for (int t=0;t<3;t++) {
        unsigned tap=t==1?0:LEFT;
        kb_step(&m,(kf_keys){LEFT,tap},none);
    }
    assert(m.p[0].step && m.p[0].x<375);
    for (int t=0;t<350;t++) kb_step(&m,(kf_keys){LEFT,0},(kf_keys){LEFT,0});
    assert(m.p[0].x==KB_LOW && m.p[1].x-m.p[0].x==KB_GAP);
    puts("PASS hit stop, buffered one-two, double tap dash and rope limits");
}

static void down(kb_match *m)
{
    m->p[0].x=390;
    m->p[1].x=570;
    m->p[0].hp=1;
    kb_step(m,none,(kf_keys){0,HAND});
    for (int t=0;t<5;t++) kb_step(m,none,none);
    assert(m->phase==COUNTING || m->verdict==STOPPAGE);
}

static void up(kb_match *m)
{
    for (int t=0;t<361 && m->phase==COUNTING;t++) {
        unsigned hit=(m->phase_time+1)%KB_COUNT_BEAT==KB_COUNT_BEAT/2?HAND:0;
        kb_step(m,(kf_keys){0,hit},none);
    }
    assert(m->phase==RESETTING && m->p[0].hp>0);
    kb_step(m,(kf_keys){0,OK},none);
}

static void test_count(void)
{
    kb_match m=setup();
    down(&m);
    int time=m.remaining;
    up(&m);
    assert(m.phase==LIVE && m.remaining==time && m.p[0].drops==1);
    down(&m);
    up(&m);
    down(&m);
    assert(m.winner==1 && m.verdict==STOPPAGE);
    m=setup();
    down(&m);
    for (int t=0;t<360;t++) kb_step(&m,(kf_keys){0,HAND},none);
    assert(m.winner==1 && m.verdict==KNOCKOUT);
    m=setup();
    m.p[0].hp=m.p[1].hp=1;
    kf_keys jab={0,HAND};
    kb_step(&m,jab,jab);
    for (int t=0;t<5;t++) kb_step(&m,none,none);
    assert(m.down==3 && m.p[0].hp==0 && m.p[1].hp==0);
    for (int t=0;t<360;t++) kb_step(&m,none,none);
    assert(m.winner==-1 && m.verdict==KNOCKOUT);
    m=setup();
    m.remaining=6;
    down(&m);
    up(&m);
    assert(m.phase==CORNER && m.scored==1);
    puts("PASS timed rises, failed count, TKO, simultaneous KO and last-tick knockdown");
}

static void test_decisions(void)
{
    kb_match m=setup();
    m.cards[0].stats[0]=(kb_stats){.landed=10,.damage=350};
    m.cards[0].stats[1]=(kb_stats){.landed=6,.damage=520};
    m.p[0].hp=510;
    m.remaining=1;
    kb_step(&m,none,none);
    assert(m.phase==CORNER && kb_grade(&m,0)==29 && kb_grade(&m,1)==28);
    for (int t=0;t<25;t++) kb_step(&m,none,none);
    kb_step(&m,(kf_keys){0,LEFT},(kf_keys){0,RIGHT});
    kb_step(&m,(kf_keys){0,HAND},(kf_keys){0,HAND});
    assert(m.phase==INTRO && m.round==1 && m.p[0].power==40 && m.p[0].hp==645);
    assert(m.p[1].gas==KB_GAS && m.p[1].boost==WATER+1);
    for (int r=1;r<3;r++) {
        m.round=r;
        kb_judge_round(&m);
        kb_judge_round(&m);
    }
    kb_decide(&m);
    assert(m.winner==0 && !strcmp(kb_result(&m),"Split decision"));
    m=setup();
    m.rounds=1;
    m.remaining=1;
    kb_step(&m,none,none);
    assert(m.phase==FINISHED && m.winner==-1 && m.verdict==DECISION);
    puts("PASS three judges, split and drawn decisions, corner choices and round transitions");
}

int main(void)
{
    test_gloves();
    test_trades();
    test_defense();
    test_timing();
    test_count();
    test_decisions();
    return 0;
}
