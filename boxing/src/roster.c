#include "bout.h"

const char *const kb_styles[]={"Outboxer","Swarmer","Counterpuncher","Slugger"};
const char *const kb_venues[]={"Switchyard Gym","Rain City Pier","Sunspire Bowl","Orbit Garden"};
const char *const kb_corners[]={"Ice pack","Second wind","Study tape"};

const kb_card kb_roster[KF_COUNT]={
    {"Beacon Bolt","Kilix hangs the belt from the beacon. The whole valley sees it shine.", OUTSIDE, REAR},
    {"Iron Press","Badger melts down the prize money to cast a bell for the new gym.", SLUGGER, BODY},
    {"Guiding Light","Keeper walks the last fan home by the light of a golden glove.", COUNTER, UPPER},
    {"Express Mail","Hare sends the belt home. The courier beats the parcel by a mile.", PRESSURE, REAR},
    {"Polar Shift","Ram opens a gym on the ridge. Gloves and hot cocoa are on the house.", SLUGGER, HOOK},
    {"Last Call","Rook orders twenty bowls of noodles. There are no rivals at this table.", PRESSURE, HOOK},
    {"Blind Spot","Cipher posts the winning combination on every screen in Null Market.", COUNTER, REAR},
    {"Ratchet","Patch builds a speed bag that keeps score. Its record lasts one day.", SLUGGER, UPPER},
    {"Gold Standard","Mara buys the old pier and opens it for free lessons every Friday.", OUTSIDE, BODY},
    {"Lockstep","Kestrel retires the visor. A second career as a referee begins.", PRESSURE, BODY},
    {"Wayfinder","Arden ties a ribbon to the belt for every town along the way home.", OUTSIDE, UPPER},
    {"Storm Warning","Mira writes a new constellation in the shape of two boxing gloves.", COUNTER, HOOK},
    {"Wild Briar","Sol plants a row of trees where the crowd waited outside the arena.", OUTSIDE, REAR},
    {"High Tide","Tamsin ferries the entire corner team home before the tide turns.", PRESSURE, UPPER},
    {"Prism Break","The morning sun hits the champion. A hundred gold belts light the city.", SLUGGER, REAR},
    {"Home Run","Pip catches a parade of paper stars in a well worn baseball cap.", OUTSIDE, HOOK},
    {"Lunch Rush","Mo signs the first autograph on a crumpled lunch bag. It goes in a frame.", SLUGGER, BODY},
    {"Lift Off","Dot hears the crowd a second time. The echo came back from space.", PRESSURE, REAR},
    {"Clockwork","Beryl finishes the gym clock. It always leaves time for one more round.", COUNTER, BODY},
    {"Eclipse","The Vice Principal puts boxing on the timetable. Homework is a victory lap.", COUNTER, UPPER}
};

const kb_shot kb_shots[KB_MOVES]={
    [IDLE]     ={"Ready",   { 0,0, 0},  0,  0,  0, 0, 0,STANCE},
    [STRAIGHT] ={"Jab",     { 5,3,10},236, 39, 78,10, 5,LEAD},
    [REAR]     ={"Cross",   {10,4,16},250, 72,140,15,12,HIGH_CROSS},
    [HOOK]     ={"Hook",    {14,4,18},211, 94,185,17,16,ARC},
    [BODY]     ={"Body",    {10,4,16},221, 55,125,13, 4,DIG},
    [UPPER]    ={"Uppercut",{17,4,22},196,112,205,22,20,LIFT},
    [SPECIAL]  ={"Signature",{19,5,25},256,160,145,25,26,DRIVE_IN}
};

int kb_height(int id)
{
    return 267+(kf_cast[id].height-192)*3/4;
}

kb_move kb_command(kf_keys k)
{
    unsigned hold=k.held|k.tap;
    if (k.tap&ART && hold&GUARD) return SPECIAL;
    if (k.tap&KB_PUNCHES && hold&DOWN) return BODY;
    if (k.tap&ART) return hold&UP?UPPER:HOOK;
    if (k.tap&FOOT) return REAR;
    return k.tap&HAND?STRAIGHT:IDLE;
}

kb_move kb_kind(const kb_boxer *p)
{
    return p->move==SPECIAL?kb_roster[p->id].finisher:p->move;
}

int kb_reach(const kb_boxer *p,kb_move move)
{
    return kb_shots[move].range+kf_cast[p->id].reach+(kb_roster[p->id].style==OUTSIDE?6:0);
}

kb_action kb_pose(const kb_boxer *p,int age)
{
    if (p->hp<=0) return DOWNED;
    if (p->stun) return p->body_hurt?FOLDED:ROCKED;
    if (p->move) {
        const kd_timing t=kb_shots[p->move].time;
        kb_move kind=kb_kind(p);
        if (p->elapsed<t.startup) {
            bool early=p->elapsed<t.startup/2;
            if (kind==STRAIGHT) return early?STANCE:JAB_START;
            if (kind==UPPER) return early?BOB:SCOOP;
            if (kind==BODY) return early?WEAVE:BOB;
            if (kind==REAR && !early) return JAB_START;
            return LOAD;
        }
        if (p->elapsed<t.startup+t.active+5) return kb_shots[kind].pose;
        if (p->elapsed<t.startup+t.active+10) {
            if (kind==UPPER) return SCOOP;
            if (kind==REAR) return HIGH_JAB;
            if (kind==BODY) return DRIVE_IN;
            return JAB_START;
        }
        return kind==BODY?SHELL:STANCE;
    }
    if (p->brain.tell) {
        kb_move plan=p->brain.plan;
        if (plan==SPECIAL) plan=kb_roster[p->id].finisher;
        return plan==BODY || plan==UPPER?WEAVE:LOAD;
    }
    if (p->high) return COVER;
    if (p->low) return SHELL;
    if (p->bent) return p->duck<5?WEAVE:BOB;
    if (p->lean>0) return LEAN;
    if (p->step) return SURGE;
    if (p->moving) {
        static const kb_action stride[]={QUICK_STEP,SHUFFLE,SURGE,STANCE};
        return stride[age/5%4];
    }
    if (p->winded) return SPENT;
    return age%45>=32?BOUNCE:STANCE;
}

const char *kb_notice(const kb_boxer *p)
{
    static const char *const text[]={"","","Counter","Parry","Slip","Guard break",
                                     "Catch breath","Ready","Combo","Need full power"};
    return p->notice==STRUCK?kb_shots[p->last].name:text[p->notice];
}

const char *kb_result(const kb_match *m)
{
    if (m->verdict==STOPPAGE) return "TKO";
    if (m->verdict==KNOCKOUT) return m->winner<0?"Double KO":"Knockout";
    if (m->winner<0) return "Draw";
    int wins=0,draws=0;
    for (int j=0;j<KB_JUDGES;j++) {
        const int *score=m->totals[j].points;
        wins+=score[m->winner]>score[1-m->winner];
        draws+=score[0]==score[1];
    }
    return wins==3?"Unanimous decision":draws?"Majority decision":"Split decision";
}
