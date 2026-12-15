#include "fight.h"

#define MOVE(start,active,recover,dmg,stun,push,advance,reach,lo,hi,level,pre,pose,launch,shots,hits) \
    {{start,active,recover},dmg,stun,push,advance,reach,lo,hi,level,pre,pose,launch,shots,hits}

/* Durations count 60 Hz ticks. Extents are measured from the fighter's
 * feet in logical pixels. Contact is evaluated once per pulse. */
static const kf_tech basics[] = {
    [NONE]       = MOVE(0,0,0, 0,0,0,0,0,0,0, MID,READY,READY,0,0,0),
    /* Even at maximum tempo, guard becomes available before a second jab. */
    [LIGHT]      = MOVE(4,3,9, 53,14,33,7,93,99,145, HIGH,WIND,JAB,0,0,1),
    [HEAVY]      = MOVE(10,4,16, 101,20,65,39,111,71,125, MID,WIND,CROSS,0,0,1),
    [ROUNDHOUSE] = MOVE(8,5,14, 87,19,58,18,128,75,129, MID,KNEE,KICK,0,0,1),
    [LOW]        = MOVE(11,5,22, 91,20,66,14,134,5,43, LOW_HIT,DUCK,SWEEP,83,0,1),
    [LIFT]       = MOVE(6,7,24, 109,20,54,25,87,45,210, MID,DUCK,RISE,201,0,1),
    [AIR_FIST]   = MOVE(4,8,9, 67,17,36,0,95,39,113, OVERHEAD,WIND,CROSS,0,0,1),
    [AIR_FOOT]   = MOVE(7,11,13, 92,19,52,0,129,8,95, OVERHEAD,TUCK,FLY,0,0,1),
    [THROW]      = MOVE(5,2,25, 130,18,123,6,56,32,127, GRAB,BLOCK,RISE,132,0,1)
};

static const kf_tech specials[] = {
    [WAVE]   = MOVE(13,4,21, 125,19,72,6,0,0,0, MID,WIND,JAB,0,1,1),
    [DRIVE]  = MOVE(12,12,23, 128,18,96,167,99,49,134, MID,WIND,CROSS,114,0,1),
    [SPIRAL] = MOVE(8,10,24, 128,21,71,81,98,18,205, MID,DUCK,RISE,212,0,1),
    [VAULT]  = MOVE(9,17,15, 147,18,81,185,123,0,87, OVERHEAD,KNEE,FLY,93,0,1),
    [QUAKE]  = MOVE(19,4,24, 108,20,61,0,0,0,0, LOW_HIT,KNEE,SWEEP,88,1,1),
    [ECHO]   = MOVE(13,9,20, 75,18,35,4,0,0,0, MID,BLOCK,JAB,0,2,1),
    [RUSH]   = MOVE(9,16,20, 58,17,24,131,102,61,133, MID,WIND,JAB,0,0,3),
    [COMET]  = MOVE(11,13,24, 125,18,82,159,115,9,50, LOW_HIT,DUCK,SWEEP,121,0,1)
};

kf_tech kf_technique(int id, kf_move move)
{
    const kf_profile *c = &kf_cast[id];
    kf_tech t = move >= SIGNATURE ? specials[c->skill] : basics[move];
    /* Tempo affects basic attacks. Even the heaviest can still chain a
     * jab into a kick. Movement, health and damage are independent. */
    if (move != NONE && move != THROW && move < SIGNATURE) {
        int tempo = c->speed >= 76 ? -1 : c->speed <= 60 ? 2 : c->speed <= 65 ? 1 : 0;
        if (move == LIGHT && tempo > 1) tempo = 1;
        t.time.startup = (uint16_t)((int)t.time.startup+tempo);
        t.time.recovery = (uint16_t)((int)t.time.recovery+tempo);
    }
    if (move == SUPER) {
        t.damage = t.damage * 7 / 4;
        t.time.startup -= 4;
        if (!t.shots) {
            t.forward += 35;
            t.reach += 18;
        }
        if (t.pulses == 1 && t.shots < 2) t.lift += 85;
    }
    if (!t.shots && move != NONE) t.reach += c->reach;
    /* At contact, even the shortest grab must overlap the narrowest
     * grounded rival. Touching two box edges is not a hit. */
    if (move == THROW && t.reach <= KF_BODY_GAP-KF_MIN_HALF_WIDTH)
        t.reach = KF_BODY_GAP-KF_MIN_HALF_WIDTH+1;
    if (move != THROW) t.damage = t.damage * c->strength / 100;
    if (move >= SIGNATURE) {
        /* Class variants keep the tell while trading speed against range. */
        if (id == 18) { t.forward += 32; t.time.startup += 2; }
        if (id == 7) { t.time.startup -= 1; t.lift += 24; }
        if (id == 14) { t.time.startup += 2; t.lift += 36; }
        if (id == 4) { t.forward += 54; t.time.startup += 3; }
        if (id == 17) { t.forward += 38; t.damage -= 6; }
        if (id == 9) { t.damage += 5; t.time.startup += 2; }
        if (id == 8) { t.forward += 36; t.time.recovery += 2; }
        if (id == 16) { t.forward -= 18; t.time.startup -= 2; }
    }
    return t;
}

const char *kf_move_name(const kf_actor *p)
{
    static const char *const names[] = {"NEUTRAL", "JAB", "CROSS", "SIDE KICK",
        "SWEEP", "UPPERCUT", "AIR PUNCH", "FLYING KICK", "THROW"};
    if (p->move >= SIGNATURE) return kf_cast[p->id].special;
    return names[p->move];
}

kd_box kf_hurt_box(const kf_actor *p)
{
    if (p->invuln || p->action == DOWNED || p->action == GETUP || p->life <= 0)
        return (kd_box){0};
    int h = kf_cast[p->id].height;
    int w = KF_MIN_HALF_WIDTH + (h>178 ? (h-178)/5 : 0);
    if (p->low) h = 94;
    else if (p->y) h = h*3/4;
    else h -= 12;
    return kd_world((kd_box){-w, 3, w, h}, p->x/KF_UNIT, p->y/KF_UNIT, p->dir);
}

kd_box kf_hit_box(const kf_actor *p)
{
    if (p->action != SWING || p->connected || p->tech.shots ||
        kd_frame(p->tech.time, (unsigned)p->tick) != KD_ACTIVE)
        return (kd_box){0};
    return kd_world((kd_box){8, p->tech.base, p->tech.reach, p->tech.top},
                    p->x/KF_UNIT, p->y/KF_UNIT, p->attack_dir);
}

kd_box kf_shot_box(const kf_shot *s)
{
    if (!s->life) return (kd_box){0};
    int r = s->radius;
    return kd_world((kd_box){-r, -r, r, r}, s->x/KF_UNIT, s->y/KF_UNIT, 1);
}

kf_pose kf_actor_pose(const kf_actor *p)
{
    switch (p->action) {
    case WALK: return p->tick % 16 < 8 ? STEP : READY;
    case CROUCH: return DUCK;
    case COVER: case DEFLECT: return p->low ? DUCK : BLOCK;
    case DASH: return p->dash_dir == p->dir ? STEP : BLOCK;
    case JUMP: return p->vy > 152 ? KNEE : TUCK;
    case SWING: {
        kd_phase phase = kd_frame(p->tech.time, (unsigned)p->tick);
        if (phase == KD_STARTUP) return p->tech.prep;
        if (phase == KD_ACTIVE) {
            if (p->tech.pulses == 3) {
                int n = p->tick - p->tech.time.startup;
                if (n == 4 || n == 5 || n == 10 || n == 11) return WIND;
                if (n >= 12) return RISE;
                if (n >= 6) return CROSS;
            }
            return p->tech.strike;
        }
        int t = p->tick - p->tech.time.startup - p->tech.time.active;
        if (t < 3) return p->tech.strike;
        if (p->y > 0) return TUCK;
        if (t*2 < p->tech.time.recovery+3) return p->tech.prep;
        return p->tech.level == LOW_HIT ? DUCK : READY;
    }
    case STUN: return HURT;
    case FALL: return p->vy > -56 ? HURT : FLOOR;
    case DOWNED: return FLOOR;
    case GETUP: return p->tick < 6 ? DUCK : BLOCK;
    case CELEBRATE: return WIN;
    case FREE: default: return READY;
    }
}
