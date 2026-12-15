#include "draw.h"

#include <math.h>
#include <stdio.h>

static void backdrop(kf_paint *v,int stage,int dim)
{
    kf_scene(v,stage,0,0);
    kf_box(v,0,0,KF_W,KF_H,DEEP,dim);
}

static void heading(kf_paint *v,const char *title,const char *what)
{
    kf_box(v,0,10,KF_W,61,DEEP,233);
    kf_slab(v,-32,10,60,61,19,RED,255);
    kf_slab(v,34,10,7,61,19,BRASS,255);
    kb_label(v,ALIGN_LEFT,72,24,32,556,PAPER,title);
    kb_label(v,ALIGN_RIGHT,930,32,19,271,BRASS,what);
    kf_box(v,0,70,960,2,BRASS,110);
}

void kb_button_draw(kf_paint *v,const kb_game *g,int i,const char *name,const char *value)
{
    kb_rect r=kb_button(g,i);
    bool on=g->choice==i;
    int h=r.h,cut=h/4;
    int x=r.x,y=r.y;
    bool title=g->screen==HOME;
    unsigned ink=on?DEEP:PAPER;
    if (title) {
        if (on) {
            kf_slab(v,x-4,y+3,r.w+4,h,cut,DEEP,238);
            kf_slab(v,x-4,y,r.w+4,h,cut,BRASS,255);
            kf_slab(v,x-5,y,7,h,cut,RED,255);
            kf_slab(v,x+r.w+4,y,6,h,cut,IVORY,255);
            kf_slab(v,x+r.w+13,y,3,h,cut,RED,255);
            kb_star(v,x+23,y+h/2,11,DEEP);
        } else {
            kf_slab(v,x-4,y,r.w+4,h,cut,DEEP,144);
            kf_slab(v,x-4,y,3,h,cut,0x617ba3,159);
            kf_slab(v,x+16,y+13,11,5,2,0x617ba3,210);
        }
        kf_type(v,ALIGN_LEFT,x+43,y+6,20,ink,name);
        return;
    }
    if (g->screen==CARD) {
        kf_slab(v,x,y,r.w,h,cut,on?BRASS:NAVY,255);
        kf_type(v,CENTER,x+r.w/2+cut/2,y+13,18,ink,name);
        return;
    }
    int font=h>48?23:19;
    kf_slab(v,x,y+2,r.w,h,cut,DEEP,160);
    kf_slab(v,x,y,r.w,h,cut,on?BRASS:NAVY,on?255:236);
    kf_slab(v,x,y,on?7:3,h,cut,on?RED:0x62779a,255);
    int offset=(h-font)/2;
    if (on) kb_star(v,x+cut/2+24,y+h/2,10,DEEP);
    int w=value?r.w/2-47:r.w-54;
    kf_type(v,ALIGN_LEFT,x+45,y+offset,kc_fit(font,w,name),ink,name);
    if (value && *value) {
        int cx=x+r.w*3/4;
        if (on) {
            kf_type(v,CENTER,x+r.w/2+9,y+offset,16,DEEP,"<");
            kf_type(v,CENTER,x+r.w-11,y+offset,16,DEEP,">");
        }
        int size=kc_fit(18,r.w/2-40,value);
        kf_type(v,CENTER,cx,y+(h-size)/2,size,on?DEEP:BLUE,value);
    }
}

static void title_screen(kf_paint *v,const kb_game *g)
{
    kf_scene(v,KF_WORLDS,0,0);
    if (v->motion) {
        for (int i=0;i<18;i++) {
            int t=(int)((g->tick+(unsigned)i*17u)%155u);
            int x=338+i*33-t/2;
            int y=531-(i*61)%241-t;
            kf_line(v,x,y,x+3,y+5,1,BRASS,175-t);
        }
    }
    kilix_asset_region logo=kilix_asset_atlas_cell(v->art+KF_LOGO,0,0);
    kf_stamp(v,logo,12,6,388,192,1,255,0,0);
    for (int i=0;i<8;i++) {
        kb_button_draw(v,g,i,kb_home[i],NULL);
        if (i==0 && g->save.active) {
            int x=324;
            kf_disc(v,x,224,10,DEEP,233);
            kb_star(v,x,224,8,BRASS);
        }
    }
    kb_footer(v,"Arrows / WASD   Move     Enter   Select","F1   How to box");
}

static void nameplate(kf_paint *v,int id,int i,int x,int y)
{
    const kb_card *c=kb_roster+id;
    unsigned color=i?BLUE:0xff5662;
    kf_box(v,x-112,y,224,3,color,255);
    kb_label(v,CENTER,x,y+12,23,216,PAPER,kf_cast[id].name);
    kb_label(v,CENTER,x,y+48,16,210,DIM,kb_styles[c->style]);
    kb_label(v,CENTER,x,y+77,19,213,color,c->call);
}

static void side_card(kf_paint *v,int id,int i,const char *corner,bool select,bool holder)
{
    int cx=i?830:130;
    unsigned color=i?BLUE:0xff495b;
    kf_box(v,cx-117,92,234,388,DEEP,170);
    kf_slab(v,cx-111,100,214,31,9,color,255);
    kf_type(v,CENTER,cx,107,kc_fit(17,200,corner),DEEP,corner);
    int t=v->motion?(int)(v->tick%96u):0;
    kb_shadow(v,cx,353,82);
    kb_action pose=holder?CHAMP:t>=79 && t<=86 && select?COVER:STANCE;
    kb_sprite(v,id,pose,i,cx,
              350-(int)(2.*sin(t*.21)),209,0);
    nameplate(v,id,i,cx,365);
}

static void choose(kf_paint *v,const kb_game *g)
{
    int a=g->fighter[0],b=g->mode==CIRCUIT?kb_final(a):g->fighter[1];
    const char *mode=g->mode==CIRCUIT?"Championship":g->mode==LOCAL?"Two players":
                     g->mode==PRACTICE?"Free sparring":"Exhibition";
    backdrop(v,1,159);
    heading(v,g->side?"Choose opponent":"Choose boxer",mode);
    side_card(v,a,0,"Red corner",!g->side,false);
    side_card(v,b,1,g->mode==CIRCUIT?"Title holder":"Blue corner",g->side,g->mode==CIRCUIT);
    for (int i=0;i<KF_COUNT;i++) {
        kb_rect r=kb_button(g,i);
        int x=r.x,y=r.y;
        unsigned color=kf_cast[i].color;
        bool on=g->choice==i;
        unsigned selected=g->side?BLUE:RED;
        kf_box(v,x-2,y-2,84,88,DEEP,255);
        kf_box(v,x,y,80,84,NAVY,255);
        kf_slab(v,x+1,y,58,80,20,color,on?149:66);
        kb_face(v,i,0,x+1,y+2,78);
        kf_box(v,x,y+80,80,4,color,241);
        if (g->save.clears&(1u<<i)) kb_star(v,x+69,y+11,10,BRASS);
        if (on) {
            sr_stroke_rect(&v->canvas,(float)x-1,(float)y-1,82,86,5,selected,1.f);
            kf_slab(v,x-2,y+61,31,22,6,selected,255);
            kf_type(v,CENTER,x+14,y+66,13,DEEP,g->side?"P2":"P1");
        }
        if (g->side && i==a) kf_box(v,x,y,80,5,RED,255);
    }
    kb_label(v,CENTER,480,470,18,415,BRASS,kf_worlds[g->choice/KF_CREW]);
    kb_footer(v,g->mode==CIRCUIT && g->save.active?"Lock in to replace your saved run":
              g->side?"Choose the blue corner":"Choose the red corner","Enter   Lock in     Esc   Back");
}

static void setup(kf_paint *v,const kb_game *g)
{
    backdrop(v,g->venue,92);
    heading(v,"Fight night",g->mode==LOCAL?"Two players":"Exhibition");
    for (int i=0;i<2;i++) side_card(v,g->fighter[i],i,i?"Blue corner":"Red corner",false,false);
    kb_label(v,CENTER,480,106,35,419,PAPER,kb_venues[g->venue]);
    kb_label(v,CENTER,480,155,17,365,BRASS,"Bout settings");
    char seconds[32],rounds[16];
    snprintf(seconds,sizeof seconds,"%d sec",kb_seconds[g->length]);
    kf_number(rounds,sizeof rounds,g->rounds);
    kb_button_draw(v,g,0,"Ring the bell",NULL);
    kb_button_draw(v,g,1,"Venue",kb_venues[g->venue]);
    kb_button_draw(v,g,2,"Rounds",rounds);
    kb_button_draw(v,g,3,"Length",seconds);
    if (g->mode!=LOCAL) kb_button_draw(v,g,4,"CPU level",kb_levels[g->level]);
    kb_footer(v,"Left / Right   Change     Enter   Select","Esc   Change opponent");
}

static void resume(kf_paint *v,const kb_game *g)
{
    const kb_tour *t=&g->save.tour;
    backdrop(v,kb_circuit_stage(t->leg),161);
    heading(v,"Championship","Saved run");
    kb_sprite(v,t->hero,STANCE,0,149,428,235,0);
    kb_sprite(v,t->rivals[t->leg],STANCE,1,807,428,235,0);
    char s[64];
    snprintf(s,sizeof s,"%s vs %s",kf_cast[t->hero].name,kf_cast[t->rivals[t->leg]].name);
    kb_label(v,CENTER,480,120,34,780,PAPER,s);
    snprintf(s,sizeof s,"Bout %d / %d    %s",t->leg+1,KB_PATH,kb_levels[kb_difficulty(g)]);
    kb_label(v,CENTER,480,180,21,445,BRASS,s);
    kb_button_draw(v,g,0,"Continue",NULL);
    kb_button_draw(v,g,1,"New championship",NULL);
    kb_button_draw(v,g,2,"Main menu",NULL);
    kb_footer(v,"A new run begins when you lock in a boxer.","Esc   Back");
}

static void camp(kf_paint *v,const kb_game *g)
{
    const kb_tour *t=&g->save.tour;
    char s[80];
    backdrop(v,g->venue,151);
    snprintf(s,sizeof s,"Bout %d / %d",t->leg+1,KB_PATH);
    heading(v,t->leg==KB_PATH-1?"Title fight":"Championship",s);
    bool holder=t->leg==KB_PATH-1;
    side_card(v,g->fighter[0],0,"Challenger",false,false);
    snprintf(s,sizeof s,"%s%s",holder?"Champion   /   ":"",kb_levels[kb_difficulty(g)]);
    side_card(v,g->fighter[1],1,s,true,holder);
    for (int j=0;j<KB_PATH;j++) {
        int x=290+64*j;
        kf_box(v,x-2,111,62,62,j==t->leg?BRASS:NAVY,255);
        kf_box(v,x,113,58,58,DEEP,230);
        kb_face(v,t->rivals[j],1,x,113,58);
        if (j<t->leg) {
            kf_box(v,x,113,58,58,DEEP,164);
            kb_star(v,x+29,142,21,BRASS);
        }
        if (j==t->leg) kf_box(v,x,178,58,4,BRASS,255);
    }
    kb_label(v,CENTER,480,207,26,415,PAPER,kb_venues[g->venue]);
    if (t->warmup==3) snprintf(s,sizeof s,"Full power    /    12%% less stamina per punch");
    else if (t->warmup) snprintf(s,sizeof s,"+%d power    /    %d%% less stamina per punch",
                                 kb_start_power(t->warmup),4*t->warmup);
    else snprintf(s,sizeof s,"Train for power and stamina");
    kb_label(v,CENTER,480,260,17,399,t->warmup?MINT:BRASS,s);
    kb_button_draw(v,g,0,"Box",NULL);
    kb_button_draw(v,g,1,"Training gym",NULL);
    kb_button_draw(v,g,2,"Main menu",NULL);
    kb_label(v,CENTER,480,467,14,566,PAPER,"Leaving after the bell counts as a loss.");
    kb_footer(v,"Three rounds   /   30 seconds each",g->layout[0]==KF_PAD?
              "A   Select     B   Back":"Enter   Select     Esc   Back");
}

static void gym(kf_paint *v,const kb_game *g)
{
    backdrop(v,0,100);
    kb_lesson lesson=(kb_lesson)g->choice;
    int id=g->fighter[0];
    heading(v,"Training gym",g->camp_gym?"Championship camp":"Switchyard");
    for (int i=0;i<kb_items(g);i++) kb_button_draw(v,g,i,kb_lessons[i],NULL);
    char s[70];
    int cx=689;
    kb_label(v,CENTER,cx,98,24,412,IVORY,kf_cast[id].name);
    if (!g->camp_gym) kb_label(v,CENTER,cx,139,14,376,BRASS,"<   Left / Right   Change boxer   >");
    else kb_label(v,CENTER,cx,139,14,391,BRASS,"Medals add 25 / 55 / 100 starting power");
    kb_shadow(v,cx,383,91);
    kb_action pose=lesson==HEAVY?DRIVE_IN:lesson==SPEED?LEAD:lesson==ROPE?ROPE_READY:
                   lesson==DEFENSE?COVER:STANCE;
    kb_sprite(v,id,pose,0,cx,382,211,0);
    if (lesson==HEAVY) kb_object(v,SANDBAG,860,362,208);
    if (lesson==SPEED) kb_object(v,PEAR,860,250,91);
    kf_slab(v,459,403,452,39,9,DEEP,226);
    if (lesson==SCHOOL) snprintf(s,sizeof s,"First time?    Start here");
    else if (lesson==SPARRING) snprintf(s,sizeof s,"Unlimited time   /   Six partner modes");
    else snprintf(s,sizeof s,"30 sec   /   Best %d   /   %s",g->save.high[lesson],
                  kb_medals[kb_medal((int)lesson,g->save.high[lesson])]);
    kb_label(v,CENTER,cx,414,17,426,MINT,s);
    kb_label(v,CENTER,480,463,19,883,IVORY,kb_drill_hint[lesson]);
    kb_footer(v,"Up / Down   Choose drill","Enter   Train     Esc   Back");
}

static void evaluation(kf_paint *v,const kb_game *g)
{
    const kb_gym *d=&g->gym;
    int medal=kb_medal((int)d->lesson,d->score);
    char s[80];
    backdrop(v,0,158);
    heading(v,"Training report",kb_lessons[d->lesson]);
    kb_shadow(v,237,402,108);
    kb_sprite(v,g->fighter[0],medal?CHEER:STANCE,0,237,398,247,0);
    kb_label(v,CENTER,238,434,21,380,IVORY,kf_cast[g->fighter[0]].name);
    snprintf(s,sizeof s,"%d   /   %s",d->score,kb_medals[medal]);
    kb_label(v,CENTER,648,112,36,508,BRASS,s);
    if (d->score>g->best_before)
        snprintf(s,sizeof s,"New best!    +%d",d->score-g->best_before);
    else snprintf(s,sizeof s,"Personal best    %d",g->best_before);
    kb_label(v,CENTER,648,175,21,470,MINT,s);
    snprintf(s,sizeof s,"Hits %d    Misses %d    Streak %d",d->hits,d->misses,d->peak);
    kb_label(v,CENTER,648,219,17,508,IVORY,s);
    if (medal<3) snprintf(s,sizeof s,"%s at %d",kb_medals[medal+1],kb_goals[d->lesson][medal]);
    else snprintf(s,sizeof s,"%d perfect",d->perfect);
    kb_label(v,CENTER,648,251,16,430,BRASS,s);
    kb_button_draw(v,g,0,"Try again",NULL);
    kb_button_draw(v,g,1,"Change drill",NULL);
    kb_button_draw(v,g,2,g->camp_gym?"Return to camp":"Main menu",NULL);
    if (g->camp_gym && g->save.tour.warmup) {
        int best=g->save.tour.warmup;
        snprintf(s,sizeof s,"Best medal    +%d power    /    %d%% less stamina per punch",
                 kb_start_power(best),4*best);
    } else snprintf(s,sizeof s,"Train to beat your best score.");
    kb_footer(v,s,"Enter   Select     Esc   Gym");
}

static void pause_panel(kf_paint *v,const kb_game *g)
{
    kf_box(v,0,0,960,540,DEEP,162);
    kf_slab(v,224,89,470,373,41,DEEP,238);
    kf_slab(v,224,457,470,5,1,BRASS,255);
    kb_label(v,CENTER,480,124,41,451,BRASS,"Time out");
    for (int i=0;i<4;i++) {
        const char *s=kb_pause[i];
        if (i==3) s=g->camp_gym?"Return to camp":g->mode==PRACTICE?"Training gym":"Main menu";
        kb_button_draw(v,g,i,s,NULL);
    }
    kb_footer(v,g->mode==CIRCUIT && g->pending_loss?"Restarting or leaving counts as a loss.":
              g->layout[0]==KF_PAD?"Start   Resume":"Esc   Resume",
              g->layout[0]==KF_PAD?"A   Select":"Enter   Select");
}

static void result(kf_paint *v,const kb_game *g)
{
    const kb_match *m=&g->match;
    char s[80];
    backdrop(v,g->venue,201);
    if (m->winner<0) snprintf(s,sizeof s,"Draw");
    else snprintf(s,sizeof s,"%s wins",kf_cast[m->p[m->winner].id].name);
    heading(v,s,kb_result(m));
    const char *const stat_names[]={"Connected","Damage","Counters","Knockdowns scored","Best combo"};
    for (int i=0;i<2;i++) {
        int x=i?776:184;
        bool win=m->winner==i;
        kb_label(v,CENTER,x,93,24,317,i?BLUE:0xff6168,kf_cast[m->p[i].id].name);
        kb_sprite(v,m->p[i].id,win?(g->champion?CHAMP:CHEER):SPENT,i,x,401,223,0);
        kb_stats a=kb_totals(m,i);
        int stats[]={a.landed,a.damage,a.counters,a.drops,a.best};
        for (int j=0;j<5;j++) {
            if (i==0) {
                kf_slab(v,295,133+j*31,362,29,6,j%2?NAVY:DEEP,224);
                kb_label(v,CENTER,480,140+j*31,15,168,DIM,stat_names[j]);
            }
            if (j==0) snprintf(s,sizeof s,"%d/%d",a.landed,a.thrown);
            else kf_number(s,sizeof s,stats[j]);
            kb_label(v,CENTER,i?608:352,140+j*31,15,100,IVORY,s);
        }
    }
    if (m->scored) {
        snprintf(s,sizeof s,"Judge totals    /    %d scored",m->scored);
        kb_label(v,CENTER,480,313,16,330,BRASS,s);
        for (int i=0;i<KB_JUDGES;i++) {
            snprintf(s,sizeof s,"%d-%d",m->totals[i].points[0],m->totals[i].points[1]);
            kb_label(v,CENTER,360+i*120,350,21,104,PAPER,s);
        }
    } else {
        snprintf(s,sizeof s,"Stopped in round %d",m->round+1);
        kb_label(v,CENTER,480,326,19,363,BRASS,s);
    }
    kb_button_draw(v,g,0,kb_again(g),NULL);
    if (g->mode!=CIRCUIT) kb_button_draw(v,g,1,"Change boxers",NULL);
    kb_button_draw(v,g,kb_items(g)-1,"Main menu",NULL);
    kb_footer(v,g->replay.count?"Left / Right    Choose       V   Instant replay":"Left / Right    Choose",
              "Enter   Select     Esc   Home");
}

static void ending(kf_paint *v,const kb_game *g)
{
    char s[80];
    bool viewing=g->screen==TROPHY;
    int id=viewing?g->choice:g->fighter[0];
    backdrop(v,3,115);
    if (v->motion) {
        uint32_t seed=98;
        for (int n=0;n<116;n++) {
            int x=(int)(kf_random(&seed)%KF_W);
            int y=(int)((kf_random(&seed)+g->tick*(unsigned)(2+n%4))%KF_H);
            kf_slab(v,x,y,3,8,n%5-2,n%3==0?BLUE:n%3==1?RED:BRASS,209);
        }
    }
    kb_label(v,CENTER,480,32,42,862,BRASS,"World champion");
    kb_shadow(v,264,422,142);
    kb_sprite(v,id,RAISE_BELT,0,264,417,293,0);
    kb_object(v,BELT,656,322,302);
    kb_label(v,CENTER,656,339,32,446,PAPER,kf_cast[id].name);
    if (viewing) snprintf(s,sizeof s,"%s    /    %s",kb_styles[kb_roster[id].style],kb_roster[id].call);
    else snprintf(s,sizeof s,"Six wins   /   %d knockouts",g->save.tour.kos);
    kb_label(v,CENTER,656,396,18,460,BRASS,s);
    kf_box(v,0,448,960,57,DEEP,209);
    kb_label(v,CENTER,480,466,17,890,IVORY,kb_roster[id].ending);
    if (viewing) kb_footer(v,"Championship collection","Enter   Records");
    else kb_footer(v,"Belt saved to records","Enter   Main menu");
}

static void records(kf_paint *v,const kb_game *g)
{
    const kb_save *p=&g->save;
    char s[96];
    int n=0;
    for (int i=0;i<KF_COUNT;i++) n+=(int)(p->clears>>i&1u);
    backdrop(v,3,186);
    snprintf(s,sizeof s,"%d / 20 belts",n);
    heading(v,"Records",s);
    snprintf(s,sizeof s,"%u wins     %u losses     %u draws     %u knockouts",
             p->wins,p->losses,p->draws,p->knockouts);
    kb_label(v,CENTER,480,91,19,860,PAPER,s);
    for (int i=0;i<KF_COUNT;i++) {
        kb_rect r=kb_button(g,i);
        int x=r.x,y=r.y;
        bool champion=(p->clears&(1u<<i))!=0;
        kf_box(v,x,y,69,69,champion?BRASS:0x3b4b68,255);
        kf_box(v,x+2,y+2,65,65,NAVY,255);
        kb_face(v,i,0,x+3,y+3,63);
        if (!champion) kf_box(v,x+1,y+1,67,67,DEEP,86);
        else kb_star(v,x+59,y+57,10,BRASS);
        if (i==g->choice)
            sr_stroke_rect(&v->canvas,(float)x-1,(float)y-1,71,71,4,IVORY,1.f);
    }
    kb_label(v,CENTER,480,293,19,520,BRASS,"Gym personal bests");
    for (int i=0;i<KB_DRILLS;i++) {
        int y=328+41*i;
        kf_slab(v,91,y,773,35,8,NAVY,245);
        kf_type(v,ALIGN_LEFT,119,y+9,16,PAPER,kb_lessons[i]);
        kb_label(v,CENTER,414,y+9,16,172,MINT,kb_medals[kb_medal(i,p->high[i])]);
        kf_number(s,sizeof s,p->high[i]);
        kb_label(v,ALIGN_RIGHT,596,y+9,16,106,PAPER,s);
        kb_label(v,ALIGN_RIGHT,837,y+9,16,198,BRASS,p->high[i]?kf_cast[p->trainee[i]].name:"-");
    }
    bool open=(p->clears&(1u<<g->choice))!=0;
    snprintf(s,sizeof s,"%s   /   %s",kf_cast[g->choice].name,open?"Enter   View ending":"Win a belt to unlock");
    kb_footer(v,s,"Arrows   Choose     Esc   Back");
}

static void guide(kf_paint *v,const kb_game *g)
{
    static const char *const sections[]={"First bell","Combinations","Defense","Styles","The count","Championship"};
    static const char *const lines[KB_PAGES][6][2]={
        {
            {"Walk","A / D or Left / Right. Double tap to dash."},
            {"Jab","F or J. Your fastest punch."},
            {"Cross","G or K. A long straight punch."},
            {"Hook","H or L. Step inside for a heavy hit."},
            {"Guard","R or I. Hold Down too for low guard."},
            {"Gamepad","A jab   B cross   X hook   Y guard. Start pauses."}
        },{
            {"Body","Down + punch. Drains the other boxer's stamina."},
            {"Uppercut","Up + hook. Catches a duck at close range."},
            {"One-two","Land a jab, then tap cross as it connects."},
            {"Finish","Follow the cross with hook or uppercut."},
            {"Power","Build gold power with clean hits, parries and slips."},
            {"Signature","Full gold bar? Hold guard and tap hook."}
        },{
            {"Duck","Hold Down to avoid straight punches and hooks."},
            {"Slip","Tap Up to lean away from straights and uppercuts."},
            {"Parry","Raise the correct guard just before impact."},
            {"Counter","Punch back quickly after a slip or parry."},
            {"Stamina","Rest to refill the green bar. Lower guard for speed."},
            {"Guard break","Blocking with an empty bar leaves you open."}
        },{
            {"Outboxer","Longer reach and a sharper jab."},
            {"Swarmer","Recovers stamina on the second hit and beyond."},
            {"Counterpuncher","Earns extra damage on a counter."},
            {"Slugger","Stronger hooks and uppercuts can power past jabs."},
            {"Training","Choose Boxing school to try eight guided lessons."},
            {"Replay","Press V on the scorecard to watch the highlight."}
        },{
            {"Down","Press any punch in green. One try per sweep."},
            {"Rise","Fill all stars before ten. Each fall gets harder."},
            {"TKO","Three trips to the canvas in one round end the bout."},
            {"Points","Three judges score hits, damage and defense."},
            {"Round","Winner gets 10. A knockdown costs a point."},
            {"Corner","Choose health, stamina or a counter boost."}
        },{
            {"Road to gold","Win six bouts to earn your boxer's belt."},
            {"Camp","Gold grants full power and 12% cheaper punches."},
            {"Two players","P1 uses WASD + F G H R. P2 uses arrows + J K L I."},
            {"Solo","Prompts follow your keyboard or gamepad."},
            {"Sparring","M changes partner behavior. V shows reach."},
            {"Menu","Esc or P pauses. Select Exit on the main menu."}
        }
    };
    char s[80];
    int p=g->page;
    snprintf(s,sizeof s,"How to box   %d / %d",p+1,KB_PAGES);
    backdrop(v,p%KF_WORLDS,186);
    heading(v,sections[p],s);
    for (int i=0;i<6;i++) {
        int y=103+i*60;
        kf_slab(v,47,y,859,51,12,NAVY,227);
        kb_label(v,ALIGN_LEFT,75,y+16,19,177,BRASS,lines[p][i][0]);
        kb_label(v,ALIGN_LEFT,264,y+17,17,620,PAPER,lines[p][i][1]);
    }
    for (int i=0;i<KB_PAGES;i++) kb_star(v,480-(KB_PAGES-1)*14+28*i,480,9,i==p?BRASS:DIM);
    kb_footer(v,"Left / Right    Change page","Enter   Next     Esc   Back");
}

static void options(kf_paint *v,const kb_game *g)
{
    backdrop(v,0,163);
    heading(v,"Options","Arcade settings");
    for (int i=0;i<KB_SETTINGS;i++) {
        int n=g->save.setting[i];
        char s[32];
        if (i==LEVEL) snprintf(s,sizeof s,"%s",kb_levels[n]);
        else if (i==ROUNDS) kf_number(s,sizeof s,1+2*n);
        else if (i==LENGTH) snprintf(s,sizeof s,"%d sec",kb_seconds[n]);
        else if (i==MOTION || i==ASSIST) snprintf(s,sizeof s,"%s",n?"On":"Off");
        else snprintf(s,sizeof s,"%d%%",n*10);
        kb_button_draw(v,g,i,kb_settings[i],s);
    }
    kb_button_draw(v,g,KB_SETTINGS,"Back",NULL);
    kb_footer(v,"Left / Right   Change     Enter   Cycle","Esc   Save and return");
}

void kb_menu(kf_paint *v,const kb_game *g)
{
    switch (g->screen) {
    case HOME: title_screen(v,g); break;
    case PICK: choose(v,g); break;
    case RESUME: resume(v,g); break;
    case SETUP: setup(v,g); break;
    case CAMP: camp(v,g); break;
    case GYM: gym(v,g); break;
    case EVALUATION: evaluation(v,g); break;
    case PAUSED: pause_panel(v,g); break;
    case CARD: result(v,g); break;
    case ENDING: case TROPHY: ending(v,g); break;
    case RECORDS: records(v,g); break;
    case GUIDE: guide(v,g); break;
    case OPTIONS: options(v,g); break;
    case TRAIN: case ARENA: case REPLAY: break;
    }
}
