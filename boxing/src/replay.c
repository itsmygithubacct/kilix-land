#include "game.h"

/* Keep the lead-in to an exchange in a bounded circular buffer. Preserve the
 * best moment separately so a quiet final bell cannot erase a good round.
 * A snapshot includes hit stop, glove position, HUD and the seeded CPU state.
 * Playback never runs the AI, advances a bout or calls the record keeper. */
void kb_capture(kb_game *g)
{
    kb_replay *r=&g->replay;
    const kb_match *m=&g->match;
    if (g->mode==PRACTICE || g->mode==ATTRACT) return;
    if (m->phase==INTRO || m->phase==RESETTING || m->phase==CORNER) {
        r->seen=r->next=r->tail=0;
        return;
    }
    if (m->phase==LIVE) {
        r->ring[r->next]=*m;
        r->next=(r->next+1)%KB_BEFORE;
        if (r->seen<KB_BEFORE) r->seen++;
    }

    int weight=0;
    if (g->sounds&(1u<<DROP)) weight=100;
    else if (g->sounds&((1u<<LIGHT_HIT)|(1u<<HEAVY_HIT)|(1u<<BODY_HIT))) {
        int side=m->last_side;
        weight=10+m->fx[1-side].force*3+kf_clamp(m->p[side].combo,1,5);
    } else if (g->sounds&((1u<<PARRY)|(1u<<DODGE)|(1u<<CRACK))) weight=5;
    if (weight && weight>=r->best) {
        r->best=weight;
        int first=(r->next+KB_BEFORE-r->seen)%KB_BEFORE;
        for (int i=0;i<r->seen;i++) r->clip[i]=r->ring[(first+i)%KB_BEFORE];
        r->count=r->seen;
        r->tail=KB_AFTER;
        /* A knockdown transitions out of LIVE on the exact impact tick. */
        if (m->phase==LIVE) return;
    }
    if (r->tail) {
        kb_match *frame=r->clip+r->count++;
        *frame=*m;
        frame->sounds=g->sounds;
        --r->tail;
    }
}

const kb_match *kb_view(const kb_game *g)
{
    return g->screen==REPLAY?&g->replay.clip[g->replay.cursor]:&g->match;
}

void kb_watch(kb_game *g,unsigned tap)
{
    kb_replay *r=&g->replay;
    if (g->screen==CARD) {
        if (!r->count) return;
        r->saved=g->choice;
        kb_open(g,REPLAY,0);
        tap=BOXES;
    }
    if (tap&(BACK|FOOT)) {
        kb_open(g,CARD,r->saved);
        return;
    }
    if (tap&BOXES) {
        r->cursor=r->half=0;
        r->paused=false;
    } else if (tap&(LEFT|RIGHT)) {
        r->cursor=kf_clamp(r->cursor+((tap&RIGHT)?1:-1),0,r->count-1);
        r->paused=true;
    } else if (tap&(OK|HAND|PAUSE)) {
        if (r->cursor==r->count-1) r->cursor=0;
        r->paused=!r->paused;
    } else if (!r->paused && ++r->half>=2) {
        r->half=0;
        if (r->cursor+1<r->count) {
            r->cursor++;
            g->sounds=kb_view(g)->sounds;
        } else r->paused=true;
    }
}
