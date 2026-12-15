#include "bout.h"

kb_stats kb_totals(const kb_match *m,int side)
{
    kb_stats t={0};
    for (int r=0;r<=m->round;r++) {
        const kb_stats *s=&m->cards[r].stats[side];
        t.thrown+=s->thrown;
        t.landed+=s->landed;
        t.damage+=s->damage;
        t.guards+=s->guards;
        t.saves+=s->saves;
        t.counters+=s->counters;
        t.drops+=s->drops;
        if (s->best>t.best) t.best=s->best;
    }
    return t;
}

/* The three judges prefer clean volume, impact, and ring craft respectively.
 * A knockdown costs a point. Give even points to an even round. */
static int measure(const kb_stats *s,int judge)
{
    switch (judge) {
    case 0: return s->landed*10+s->counters*2+s->damage/80;
    case 1: return s->damage+s->counters*10;
    default: return s->landed*6+s->counters*6+s->saves*3+s->guards;
    }
}

void kb_judge_round(kb_match *m)
{
    if (m->scored>m->round) return;
    kb_round *r=m->cards+m->round;
    for (int j=0;j<KB_JUDGES;j++) {
        int diff=measure(r->stats,j)-measure(r->stats+1,j);
        int margin=(diff>0)-(diff<0)+r->stats[0].drops-r->stats[1].drops;
        margin=kf_clamp(margin,-3,3);
        for (int i=0;i<2;i++) {
            int score=10+kf_clamp(i?-margin:margin,-3,0);
            r->judge[j].points[i]=score;
            m->totals[j].points[i]+=score;
        }
    }
    m->scored++;
}

void kb_decide(kb_match *m)
{
    int wins[2]={0};
    for (int j=0;j<KB_JUDGES;j++) {
        const int *p=m->totals[j].points;
        if (p[0]!=p[1]) wins[p[1]>p[0]]++;
    }
    m->winner=wins[0]>=2?0:wins[1]>=2?1:KB_NO_WINNER;
    m->verdict=DECISION;
    m->phase=FINISHED;
    m->phase_time=0;
    m->sounds|=(1u<<TRIPLE_BELL)|(1u<<CROWD);
}

int kb_grade(const kb_match *m,int side)
{
    int sum=0;
    for (int j=0;j<KB_JUDGES;j++) sum+=m->totals[j].points[side];
    return sum;
}
