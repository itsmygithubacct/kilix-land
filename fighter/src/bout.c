#include "fight.h"

#include <stdlib.h>
#include <string.h>

enum { GRAVITY = 14, JUMP_SPEED = 279, WALL_L = KF_LEFT*KF_UNIT,
       WALL_R = KF_RIGHT*KF_UNIT, GAP = 85*KF_UNIT, GUARD_WAIT = 80 };

int kf_clamp(int n, int low, int high)
{
    return n < low ? low : n > high ? high : n;
}

uint32_t kf_random(uint32_t *s)
{
    if (!*s) *s = 0x91beef33u;
    *s ^= *s << 13;
    *s ^= *s >> 17;
    *s ^= *s << 5;
    return *s;
}

static void sound(kf_bout *b, kf_cue cue)
{
    b->sounds |= 1u << cue;
}

static void fx(kf_bout *b, kf_event type, int side, int x, int y, int life)
{
    unsigned n = b->fx_next++ % KF_FX;
    b->effects[n] = (kf_effect){type, x, y, side, 0, life, b->p[side].dir,
        b->tick*5129u + n*317u};
}

static void at(kf_bout *b, kf_event type, int side, int height, int life)
{
    kf_actor *p = &b->p[side];
    fx(b, type, side, p->x/KF_UNIT, p->y/KF_UNIT + height, life);
}

static void notice(kf_actor *p, const char *text)
{
    p->notice = text;
    p->notice_ticks = 42;
}

static void action(kf_actor *p, kf_action a, int duration)
{
    p->tick = 0;
    p->action = a;
    p->lock = duration;
    p->low = a == CROUCH;
    p->armored = false;
    if (a != SWING) p->move = NONE;
}

static void start_round(kf_bout *b)
{
    ++b->round;
    b->phase = b->training ? LIVE : INTRO;
    b->phase_tick = 0;
    b->clock = b->limit * KF_HZ;
    b->freeze = b->shake = b->flash = b->idle = b->super_ticks = 0;
    b->result = -1;
    b->lead = 0;
    b->timed_out = false;
    memset(b->shot, 0, sizeof b->shot);
    memset(b->effects, 0, sizeof b->effects);
    for (int i = 0; i < 2; ++i) {
        kf_actor *p = &b->p[i];
        *p = (kf_actor){.id=p->id, .x=(i ? 678 : 282)*KF_UNIT, .dir=i ? -1 : 1,
              .guard=KF_MAX_GUARD, .power=b->training ? 100 : p->power,
              .life=kf_cast[p->id].life, .best_combo=p->best_combo};
        p->trailing = p->life;
        b->cpu[i] = (kf_cpu){.random=b->cpu[i].random, .thought=10};
    }
}

void kf_bout_init(kf_bout *b, int a, int c, int stage, int seconds,
                  bool training, uint32_t seed)
{
    *b = (kf_bout){.stage=kf_clamp(stage, 0, KF_WORLDS-1),
                   .limit=kf_clamp(seconds, 1, 999),
                   .rounds={.target=2}, .training=training};
    b->p[0].id = kf_clamp(a, 0, KF_COUNT-1);
    b->p[1].id = kf_clamp(c, 0, KF_COUNT-1);
    b->cpu[0].random = kf_random(&seed);
    /* Consecutive outputs of a xorshift are the same stream one turn
     * apart. An extra decision by side 0 could lock both AIs in sync. */
    seed ^= UINT32_C(0x9e3779b9);
    b->cpu[1].random = kf_random(&seed);
    start_round(b);
}

static bool neutral(const kf_actor *p)
{
    return p->action == FREE || p->action == WALK || p->action == COVER ||
           p->action == CROUCH;
}

static bool floating(const kf_actor *p)
{
    return p->y > 0 || p->vy > 0;
}

static int axis(unsigned keys)
{
    return ((keys & RIGHT) != 0) - ((keys & LEFT) != 0);
}

enum { CMD_JUMP = MOVE_COUNT, CMD_DASH };

static void commands(kf_actor *p, kf_keys key)
{
    unsigned tap = key.tap, held = key.held | tap;
    uint16_t ctx = (uint16_t)held;
    if (tap & (LEFT|RIGHT)) {
        uint16_t code = (tap & LEFT) ? LEFT : RIGHT;
        uint16_t seq[2] = {code, code};
        kd_record(&p->history, code);
        if (kd_sequence(&p->history, seq, 2, 13)) {
            kd_push(&p->commands, (kd_command){CMD_DASH, code, 5});
            p->history = (kd_history){0};
        }
    }
    if (tap & UP)
        kd_push(&p->commands, (kd_command){CMD_JUMP, ctx, 6});
    kf_move move = NONE;
    if (tap & ART) move = SIGNATURE;
    else if ((tap & (HAND|FOOT)) && (held & HAND) && (held & FOOT))
        move = THROW;
    else if (tap & HAND)
        move = held & DOWN ? LIFT : (axis(held) == p->dir ? HEAVY : LIGHT);
    else if (tap & FOOT) move = held & DOWN ? LOW : ROUNDHOUSE;
    if (move != NONE) {
        /* Adjacent press events arrive on either side of a fixed tick on
         * many keyboards. Give a simultaneous chord priority over a jab. */
        if (move == THROW) p->commands = (kd_buffer){0};
        kd_push(&p->commands, (kd_command){(uint16_t)move, ctx, 9});
    }
}

static bool can_cancel(const kf_actor *p, kf_move next)
{
    if (p->action != SWING || !p->connected || p->blocked ||
        floating(p) || p->chain >= 3) return false;
    if (p->move == LIGHT)
        return next == ROUNDHOUSE || next == HEAVY || next == LIFT ||
               next == LOW || next == SIGNATURE;
    return (p->move == ROUNDHOUSE || p->move == HEAVY) && next == SIGNATURE;
}

static void begin_attack(kf_bout *b, int side, kf_move move)
{
    kf_actor *p = &b->p[side];
    if (b->training) b->idle=0;
    if (p->action == SWING) ++p->chain;
    else p->chain = 0;
    if (move == SIGNATURE && p->power == KF_MAX_POWER) {
        move = SUPER;
        p->power = 0;
        b->super_ticks = 30;
        b->super_side = side;
        b->freeze = 14;
        at(b, FX_POWER, side, 93, 25);
        sound(b, S_SUPER);
    }
    action(p, SWING, 0);
    p->move = move;
    p->tech = kf_technique(p->id, move);
    p->connected = p->blocked = false;
    p->attack_dir = p->dir;
    p->parry = 0;
    p->low = move == LOW || (move >= SIGNATURE && p->tech.level == LOW_HIT);
    if (floating(p)) p->air_used = true;
    else p->vx = 0;
    if (move >= SIGNATURE) {
        p->special_wait = 65;
        p->armored = kf_cast[p->id].skill == DRIVE || move == SUPER;
        at(b, FX_RELEASE, side, 84, p->tech.time.startup+6);
        sound(b, S_CAST);
    }
}

static bool try_command(kf_bout *b, int side)
{
    kf_actor *p = &b->p[side];
    for (unsigned i = 0; i < p->commands.count; ++i) {
        kd_command cmd = p->commands.items[i];
        if (cmd.id == CMD_JUMP || cmd.id == CMD_DASH) {
            if (!neutral(p)) continue;
            if (cmd.id == CMD_JUMP) {
                action(p, JUMP, 0);
                p->vx = axis(cmd.context) * (kf_cast[p->id].speed + 29);
                p->vy = JUMP_SPEED;
            } else {
                action(p, DASH, 10);
                p->dash_dir = cmd.context == RIGHT ? 1 : -1;
                p->vx = p->dash_dir * (kf_cast[p->id].speed + 117);
                if (p->dash_dir != p->dir) p->invuln = 4;
            }
            at(b, FX_DUST, side, 0, 15);
            sound(b, S_DASH);
        } else {
            kf_move move = (kf_move)cmd.id;
            if (p->action == JUMP && !p->air_used) {
                move = move == ROUNDHOUSE || move == LOW || move == SIGNATURE ?
                       AIR_FOOT : AIR_FIST;
            } else if (!neutral(p) && !can_cancel(p, move) &&
                       !(p->action == DASH && p->tick >= 4) &&
                       !(move == THROW && p->action == SWING &&
                         p->tick <= 2 && (p->move==LIGHT || p->move==ROUNDHOUSE)))
                continue;
            if (move == SIGNATURE && p->special_wait && p->power < 100)
                continue;
            begin_attack(b, side, move);
        }
        (void)kd_take(&p->commands, i);
        return true;
    }
    return false;
}
static void launch(kf_bout *b, int side)
{
    kf_actor *p = &b->p[side];
    kf_special kind = kf_cast[p->id].skill;
    bool big = p->move == SUPER;
    int speed = kind == QUAKE ? 126 : (p->id == 11 ? 180 : 147);
    int height = kind == QUAKE ? 22 : p->id == 19 ? 115 : 95;
    if (p->id == 15) height = 69;
    if (kind == ECHO && p->tick > p->tech.time.startup) height -= 32;
    /* Each side owns enough slots for two overlapping double bursts.
     * Simultaneous casts never steal the opponent's second shot. */
    for (int i=side; i<KF_SHOTS; i+=2) {
        if (b->shot[i].life) continue;
        b->shot[i] = (kf_shot){.owner=side, .tech=p->tech,
            .super=big, .life=106, .x=p->x + p->dir*74*KF_UNIT, .y=height*KF_UNIT,
            .vx=p->dir*(speed + (big ? 50 : 0)), .radius=big ? 32 : 20};
        sound(b, S_SWISH);
        return;
    }
}

static void swing(kf_bout *b, int side)
{
    kf_actor *p = &b->p[side];
    kd_phase phase = kd_frame(p->tech.time, (unsigned)p->tick);
    int live = p->tick - p->tech.time.startup;
    if (phase == KD_ACTIVE) {
        if (p->tech.shots && (!live || (p->tech.shots==2 && live+1==p->tech.time.active)))
            launch(b, side);
        if (!live || (p->tech.pulses == 3 && (live==6 || live==12))) {
            p->connected = p->blocked = false;
            if (!p->tech.shots) sound(b, S_SWISH);
        }
    }
    if (p->move == AIR_FIST || p->move == AIR_FOOT) return;
    if (p->move >= SIGNATURE && kf_cast[p->id].skill == VAULT && live == -5)
        p->vy = 151;
    if (p->move >= SIGNATURE && kf_cast[p->id].skill == SPIRAL && live == 0)
        p->vy = 132;
    int duration = p->tech.time.active + 3;
    if (live >= -3 && live < p->tech.time.active) {
        int stride = p->tech.forward * KF_UNIT;
        p->vx = p->attack_dir * (stride*(live+4)/duration - stride*(live+3)/duration);
        if (p->move >= SIGNATURE && p->tech.forward > 80 && p->tick%4==0)
            at(b, FX_DASH, side, 46, 9);
    } else p->vx = 0;
    if (phase == KD_RECOVERY) p->armored = false;
}

static void take_turn(kf_bout *b, int side, kf_keys key)
{
    kf_actor *p = &b->p[side];
    ++p->tick;
    if (p->parry > 0) --p->parry;
    if (p->parry_wait > 0) --p->parry_wait;
    if (p->invuln > 0) --p->invuln;
    if (p->special_wait > 0) --p->special_wait;
    if (p->guard_delay > 0) --p->guard_delay;
    else if (p->guard < KF_MAX_GUARD && !(b->tick % 2)) ++p->guard;
    if (p->action == SWING && kd_frame(p->tech.time,(unsigned)p->tick) == KD_DONE)
        action(p, floating(p) ? JUMP : FREE, 0);
    if (p->lock && --p->lock == 0) {
        if (p->action == DOWNED) action(p, GETUP, 10);
        else action(p, floating(p) ? JUMP : FREE, 0);
        p->vx = 0;
    }
    if (neutral(p) || p->action == JUMP)
        p->dir = p->x < b->p[1-side].x ? 1 : -1;
    if (neutral(p)) {
        p->juggle = 0;
        p->air_used = false;
    }
    (void)try_command(b, side);
    if (neutral(p)) {
        unsigned keys = key.held | key.tap;
        bool low = (keys & DOWN) != 0;
        int dx = axis(keys);
        p->walking_back = dx == -p->dir;
        kf_action a = keys & GUARD ? COVER : low ? CROUCH : dx ? WALK : FREE;
        if (p->action != a) action(p, a, 0);
        p->low = low;
        p->vx = a == WALK ? (kf_cast[p->id].speed * dx * (p->walking_back ? 3 : 4))/4 : 0;
        if ((key.tap & GUARD) && !p->parry_wait) {
            p->parry = 4;
            p->parry_wait = 23;
        }
    } else if (p->action == SWING) swing(b, side);
    else if (p->action == STUN || p->action == DEFLECT) p->vx = p->vx*4/5;
    else if (p->action == DASH && p->tick%3 == 0)
        at(b, FX_DASH, side, 33, 9);
    kd_advance(&p->commands);
    kd_age(&p->history);
}

static void physics(kf_bout *b)
{
    int lead = b->lead;
    for (int i = 0; i < 2; ++i) {
        kf_actor *p = b->p+i;
        p->x = kf_clamp(p->x+p->vx, WALL_L, WALL_R);
        if (p->y || p->vy) {
            p->y += p->vy;
            p->vy -= GRAVITY;
            if (p->y <= 0) {
                p->y = p->vy = p->vx = 0;
                if (p->action == FALL || !p->life) {
                    action(p, DOWNED, 24);
                    sound(b, S_LAND);
                } else if (p->action == JUMP || p->air_used)
                    action(p, FREE, 0);
                p->air_used = false;
                at(b, FX_DUST, i, 0, 13);
            }
        }
    }
    kf_actor *l = b->p+lead, *r = b->p+1-lead;
    if (abs(l->y-r->y) >= 118*KF_UNIT || l->action==DOWNED || r->action==DOWNED) {
        if (l->x > r->x) b->lead = 1-lead;
    } else (void)kd_separate(&l->x, &r->x, GAP, WALL_L, WALL_R);
}

static void power(kf_bout *b, int side, int gain)
{
    kf_actor *p = b->p+side;
    if (p->power >= KF_MAX_POWER) return;
    p->power = kf_clamp(p->power + gain, 0, KF_MAX_POWER);
    if (p->power == KF_MAX_POWER) {
        sound(b, S_POWER);
        at(b, FX_POWER, side, 85, 18);
    }
}

typedef struct contact {
    bool landed, projectile, super, grab;
    kf_tech tech;
    int x, y, dir, pulse;
} contact;

/* Capture both sides against the same frame. A hit must not erase the
 * other side's already active strike before it can be resolved. */
static contact find_hit(kf_bout *b, int side)
{
    kf_actor *p = b->p+side, *other = b->p+1-side;
    kd_box hurt = kf_hurt_box(other), impact;
    if (other->action == FALL && other->juggle >= 2) return (contact){0};
    for (int i = 0; i < KF_SHOTS; ++i) {
        kf_shot *s = &b->shot[i];
        if (s->owner != side || !kd_overlap(kf_shot_box(s),hurt,&impact)) continue;
        s->life = 0;
        return (contact){true,true,s->super,false,s->tech,
                (impact.left+impact.right)/2, (impact.bottom+impact.top)/2,
                s->vx>0 ? 1 : -1, 0};
    }
    if (!kd_overlap(kf_hit_box(p), hurt, &impact)) return (contact){0};
    bool grab = p->move == THROW;
    if (grab && (floating(other) || other->action == STUN ||
                 other->action == DEFLECT)) return (contact){0};
    p->connected = true;
    int pulse = p->tech.pulses > 1 ? (p->tick-p->tech.time.startup)/6 : 0;
    return (contact){true,false,p->move==SUPER,grab,p->tech,
            (impact.left+impact.right)/2,(impact.bottom+impact.top)/2,
            p->attack_dir,pulse};
}

static void do_hit(kf_bout *b, int side, contact h, bool trade)
{
    kf_actor *p = &b->p[side], *d = &b->p[1-side];
    bool low = d->low;
    bool guarded = !trade && !h.grab &&
        (d->action==COVER || d->action==DEFLECT || (neutral(d) && d->walking_back))
        && (low || h.tech.level != LOW_HIT) && (!low || h.tech.level != OVERHEAD);
    bool counter = d->action == SWING &&
        kd_frame(d->tech.time,(unsigned)d->tick)==KD_STARTUP;
    int damage = h.tech.damage;
    bool heavy = damage >= 95 || h.super;
    if (guarded && d->parry) {
        d->parry = 0;
        d->guard = KF_MAX_GUARD;
        if (!h.projectile) {
            action(p, STUN, 25);
            p->vx = -h.dir*44;
        }
        notice(d,"PARRY");
        fx(b, FX_PARRY, 1-side, h.x, h.y, 22);
        sound(b,S_PARRY);
        power(b,1-side,24);
        b->freeze = 9;
        return;
    }
    bool broken = false;
    if (guarded) {
        d->guard_delay = GUARD_WAIT;
        d->guard = kf_clamp(d->guard - damage/4 - 6,0,KF_MAX_GUARD);
        if (d->guard) {
            action(d,DEFLECT,heavy?13:9);
            d->low = low;
            d->vx = h.dir*h.tech.push;
            if (!h.projectile) p->blocked = true;
            if (h.projectile || h.super)
                d->life = kf_clamp(d->life - damage/12, 1, d->life);
            fx(b,FX_CHIP,1-side,h.x,h.y,12);
            sound(b,S_GUARD);
            power(b,side,4);
            power(b,1-side,5);
            b->freeze = 4;
            return;
        }
        d->guard = 45;
        broken = true;
    }
    if (d->armored && !trade && !h.grab && !h.super && d->life > damage) {
        d->life -= damage/2;
        d->armored = false;
        notice(d,"ARMOR");
        fx(b,FX_CHIP,1-side,h.x,h.y,15);
        sound(b,S_GUARD);
        b->freeze = 4;
        return;
    }
    if (!p->combo_ticks || (d->action != STUN && d->action != FALL))
        p->combo = p->combo_damage = 0;
    ++p->combo;
    p->combo_ticks = 62;
    if (p->combo > p->best_combo) p->best_combo = p->combo;
    damage = damage * kf_clamp(110-10*p->combo,55,100) / 100;
    if (counter) damage += damage/6;
    if (broken) damage += 18;
    d->life = kf_clamp(d->life-damage,0,d->life);
    d->parry = 0;
    p->last_damage = damage;
    p->combo_damage += damage;
    int lift = h.tech.lift;
    if (h.tech.pulses == 3 && h.pulse == 2) lift = h.super ? 186 : 110;
    if (!d->life && lift < 122) lift = 122;
    if (lift || floating(d)) {
        ++d->juggle;
        action(d,FALL,0);
        d->vy = kf_clamp(lift, 64, 240);
        d->vx = h.dir*(h.tech.push+17);
    } else {
        action(d, STUN, broken ? 36 : h.tech.stun + (counter?4:0));
        d->vx = h.dir*h.tech.push*2;
    }
    if (broken) notice(p, "GUARD BREAK");
    else if (counter) notice(p,"COUNTER");
    else if (h.grab) notice(p,"THROW");
    else if (trade) notice(p,"TRADE");
    if (!h.super) power(b,side,7+damage/12);
    power(b,1-side,4+damage/14);
    fx(b,broken ? FX_BREAK : heavy ? FX_HEAVY : FX_HIT,side,h.x,h.y,heavy?18:13);
    sound(b,broken ? S_BREAK : heavy ? S_HEAVY : S_HIT);
    b->idle = 0;
    int stop = h.super ? 10 : heavy ? 7 : 4;
    if (stop > b->freeze) b->freeze = stop;
    if (heavy) b->flash=4;
    b->shake = heavy ? 10 : 5;
}
static void projectiles(kf_bout *b)
{
    for (int i = 0; i < KF_SHOTS; ++i) {
        kf_shot *s = b->shot+i;
        if (!s->life) continue;
        s->x += s->vx;
        if (b->p[s->owner].id == 15)
            s->y += s->life%20<10 ? 23 : -23;
        if (s->x < 0 || s->x > KF_W*KF_UNIT) s->life = 0;
        else --s->life;
        for (int j = 0; j < i; ++j) {
            kf_shot *other = &b->shot[j];
            if (s->owner == other->owner ||
                !kd_overlap(kf_shot_box(s), kf_shot_box(other), NULL)) continue;
            fx(b,FX_CLASH,s->owner,s->x/KF_UNIT,s->y/KF_UNIT,17);
            sound(b,S_PARRY);
            if (!other->super || s->super) other->life = 0;
            if (!s->super || other->super) s->life = 0;
        }
    }
}

static void update_effects(kf_bout *b)
{
    for (int i = 0; i < KF_FX; ++i) {
        kf_effect *fxp = b->effects+i;
        if (fxp->life && ++fxp->age >= fxp->life) fxp->life = 0;
    }
    if (b->shake) --b->shake;
    if (b->flash) --b->flash;
    if (b->super_ticks) --b->super_ticks;
    for (int i = 0; i < 2; ++i) {
        kf_actor *p = b->p+i;
        if (p->combo_ticks) --p->combo_ticks;
        if (p->notice_ticks) --p->notice_ticks;
        if (p->life < p->trailing && b->idle > 16)
            p->trailing = kf_clamp(p->trailing-9,p->life,p->trailing);
    }
}

static void end_round(kf_bout *b)
{
    b->phase = FINISH;
    b->phase_tick = 0;
    b->timed_out = b->clock == 0 && b->p[0].life && b->p[1].life;
    /* Compare life fractions. A full bar always ties another full bar. */
    b->result = kd_round_end(&b->rounds,
        b->p[0].life*kf_cast[b->p[1].id].life,
        b->p[1].life*kf_cast[b->p[0].id].life);
    b->super_ticks = 0;
    b->freeze = 13;
    sound(b,S_KO);
    memset(b->shot,0,sizeof b->shot);
    for (int i = 0; i < 2; ++i) b->p[i].commands = (kd_buffer){0};
}

void kf_bout_step(kf_bout *b, const kf_keys keys[2])
{
    b->sounds = 0;
    if (b->phase == COMPLETE) return;
    ++b->tick;
    if (b->phase == LIVE) {
        for (int i = 0; i < 2; ++i) commands(b->p+i,keys[i]);
    }
    if (b->freeze) {
        --b->freeze;
        if (b->flash) --b->flash;
        return;
    }
    ++b->phase_tick;
    update_effects(b);
    if (b->phase == INTRO) {
        if (b->phase_tick == 1) sound(b,S_READY);
        if (b->phase_tick >= KF_INTRO) {
            b->phase_tick = 0;
            b->phase = LIVE;
            sound(b,S_START);
        }
        return;
    }
    if (b->phase == FINISH) {
        physics(b);
        for (int i = 0; i < 2; ++i) {
            kf_actor *p = b->p+i;
            if (p->action != FALL && !floating(p)) {
                p->vx = 0;
                if (!p->life) action(p,DOWNED,0);
                else if (i==b->result && b->phase_tick >= 24) action(p,CELEBRATE,0);
                else if (b->phase_tick >= 12) action(p,FREE,0);
            }
        }
        if (b->phase_tick >= KF_FINISH) {
            if (kd_winner(&b->rounds)>=0) b->phase = COMPLETE;
            else start_round(b);
        }
        return;
    }
    ++b->idle;
    for (int i = 0; i < 2; ++i) take_turn(b,i,keys[i]);
    physics(b);
    projectiles(b);
    contact hits[2];
    hits[0] = find_hit(b,0);
    hits[1] = find_hit(b,1);
    if (hits[0].landed && hits[1].landed) {
        if (hits[0].grab && hits[1].grab) {
            for (int i = 0; i < 2; ++i) {
                kf_actor *p=b->p+i;
                action(p,DEFLECT,10);
                p->vx = -p->dir*126;
                notice(p,"TECH");
                hits[i].landed = false;
            }
            fx(b,FX_CLASH,0,hits[0].x,hits[0].y,17);
            sound(b,S_PARRY);
        } else for (int i=0;i<2;++i) if (hits[i].grab) hits[i].landed=false;
    }
    for (int i = 0; i < 2; ++i)
        if (hits[i].landed) do_hit(b,i,hits[i],hits[1-i].landed);
    if (b->training) {
        for (int i = 0; i < 2; ++i) {
            kf_actor *p=b->p+i;
            if (!p->life) p->life = 1;
            if (b->idle > 104) {
                p->life = p->trailing = kf_cast[p->id].life;
                p->power = KF_MAX_POWER;
            }
        }
    } else {
        --b->clock;
        if (b->clock <= 10*KF_HZ && b->clock%KF_HZ==0) sound(b,S_TICK);
        if (!b->clock || !b->p[0].life || !b->p[1].life) end_round(b);
    }
}
