#include "draw.h"

#include <inttypes.h>
#include <stdio.h>

static void backdrop(kf_paint *v,int stage)
{
    sr_clear(&v->canvas,NAVY);
    sr_blit(&v->canvas,&v->scene[stage],-32,0);
    for (int y=0;y<=35;++y) {
        kf_box(v,0,y*10,KF_W,10,INK,124+y*4);
    }
    kf_box(v,0,342,KF_W,198,INK,255);
    for (int i=0;i<13;++i)
        kf_slab(v,i*94-84,0,35,KF_H,203,stage_colors[stage],9);
    kf_slab(v,0,461,KF_W,10,13,stage_colors[stage],69);
    kf_slab(v,0,477,KF_W,2,8,stage_colors[stage],109);
}

static void scene(kf_paint *v,int stage)
{
    /* Positive keys are reserved for the four ring canvases. */
    if (v->layer_key!=-stage-1) {
        kf_paint surface=*v;
        surface.canvas=v->layer;
        backdrop(&surface,stage);
        v->layer_key=-stage-1;
    }
    sr_blit(&v->canvas,&v->layer,0,0);
}

static void heading(kf_paint *v,const char *title,const char *context)
{
    kf_slab(v,-33,14,613,58,19,INK,247);
    kf_slab(v,-22,14,58,58,19,GOLD,255);
    kf_slab(v,42,14,5,58,19,PEARL,255);
    kf_slab(v,608,14,375,58,19,NAVY,233);
    kf_slab(v,590,14,6,58,19,GOLD,252);
    kw_fit(v,ALIGN_LEFT,75,25,35,483,PEARL,title);
    kw_fit(v,ALIGN_RIGHT,927,33,20,286,SUN,context);
}

static void footer(kf_paint *v,const char *left,const char *right)
{
    kf_box(v,0,504,KF_W,36,INK,247);
    kf_box(v,0,504,KF_W,2,0x49709d,245);
    kf_slab(v,20,516,6,14,5,GOLD,255);
    kw_fit(v,ALIGN_LEFT,35,516,14,448,PEARL,left);
    kw_fit(v,ALIGN_RIGHT,935,516,14,442,SUN,right);
}

static void buttons(kf_paint *v,const kw_game *g)
{
    for (int i=0;i<kw_menu_size(g);++i) {
        kw_rect r=kw_tile(g->screen,i);
        bool active=i==g->cursor;
        if (active) kw_sheen(v,r.x,r.y+1,r.w,r.h-2,GOLD);
        else {
            kf_slab(v,r.x,r.y,r.w,r.h,r.h/3,NAVY,g->screen==TITLE?137:237);
            kf_slab(v,r.x,r.y,3,r.h,r.h/3,0x4279b0,241);
        }
        int h=g->screen==TITLE?20:21;
        int y=r.y+(r.h-h)/2;
        unsigned c=active?INK:PEARL;
        if (active) kw_star(v,r.x+26,y+h/2,11,c,255);
        else kf_slab(v,r.x+23,y+6,5,h-11,4,0x669ed5,255);
        kf_type(v,ALIGN_LEFT,r.x+47,y,h,c,kw_menu_label(g,i));
        if (g->screen==TITLE && !i && g->save.active)
            kf_type(v,ALIGN_RIGHT,r.x+r.w-9,y+4,12,active?NAVY:SUN,"SAVED");
    }
}

static void title(kf_paint *v,const kw_game *g)
{
    kf_scene(v,KF_WORLDS,0,0);
    kf_slab(v,-121,0,456,KF_H,107,INK,48);
    if (v->motion) {
        uint32_t state=543;
        for (int j=0;j<34;++j) {
            unsigned a=kf_random(&state),speed=1+a%3;
            int x=300+(int)((a+v->tick*speed)%724u);
            int y=503-(int)((a/7+v->tick*speed)%517u);
            kf_slab(v,x,y,2,2+(int)speed,4,a%2?SUN:PEARL,151);
        }
    }
    kw_logo(v,17,3,391);
    buttons(v,g);
    footer(v,"Arrows / WASD   Move     Enter   Select","F1   How to play");
}

static void panel(kf_paint *v,int x,int y,int w,int h,unsigned color)
{
    kf_box(v,x-3,y-3,w+6,h+6,INK,255);
    kf_box(v,x,y,w,h,0x142042,247);
    kf_box(v,x,y,w,3,color,255);
    kf_box(v,x,y+h-3,w,3,color,255);
    for (int j=0;j<6;++j)
        kf_slab(v,x+6+j*14,y+6,8,8,5,color,175-j*23);
}

static void fighter_card(kf_paint *v,const kw_game *g,int i,int id)
{
    unsigned c=team_colors[i];
    int x=i?825:135,d=i?-1:1;
    kf_slab(v,x-117,103,220,269,17,c,37);
    kf_slab(v,x-104,104,200,26,8,c,255);
    const char *player=g->mode==TOUR && i?"Defending champ":
                       g->mode==PRACTICE && i?"Partner":kw_side(g,i);
    kf_type(v,CENTER,x,110,15,INK,player);
    kf_glow(v,x,240,115,c,83);
    sr_canvas_set_clip(&v->canvas,x-132,131,263,251);
    int bob=v->motion && g->choosing==i?(int)(v->tick/19%2u)*2:0;
    kw_body(v,id,STANCE,d,x,370,227+bob,255,c,
            i && id==g->pick[0]?60:0);
    sr_canvas_reset_clip(&v->canvas);
    kf_slab(v,x-119,376,232,114,11,INK,246);
    kf_slab(v,x-113,376,226,3,0,c,255);
    kw_fit(v,CENTER,x,387,22,216,PEARL,kf_cast[id].name);
    kf_head(v,CENTER,x,419,14,MUTED,styles[wrestlers[id].style]);
    kw_fit(v,CENTER,x,444,17,208,c,wrestlers[id].finisher);
    int bars[]={kf_cast[id].strength-87,kw_walk_speed(id)-45};
    for (int k=0;k<2;++k) {
        int left=x-97+102*k;
        kf_type(v,ALIGN_LEFT,left,471,10,PEARL,k?"SPD":"PWR");
        kf_box(v,left+29,473,64,6,0x39476a,255);
        kf_box(v,left+29,473,kf_clamp(12+bars[k]*2,12,64),6,c,255);
    }
}

static void select_screen(kf_paint *v,const kw_game *g)
{
    int current=g->pick[g->choosing];
    int opponent=g->mode==TOUR?kw_final(current):g->pick[1];
    scene(v,current/KF_CREW);
    heading(v,"Choose wrestler",game_modes[g->mode]);
    fighter_card(v,g,0,g->pick[0]);
    fighter_card(v,g,1,opponent);
    for (int pass=0;pass<2;++pass) for (int i=0;i<KF_COUNT;++i) {
        kw_rect r=kw_tile(PICK,i);
        bool focus=i==current;
        bool fixed=g->choosing && g->pick[0]==i;
        if (focus!=(pass!=0)) continue;
        unsigned color=focus?team_colors[g->choosing]:fixed?P1:0x263458;
        int w=focus?5:fixed?3:1;
        kf_box(v,r.x-w,r.y-w,r.w+2*w,r.h+2*w,color,255);
        kf_box(v,r.x,r.y,r.w,r.h,NAVY,255);
        kf_slab(v,r.x,r.y,r.w-17,r.h,17,kf_cast[i].color,focus?153:69);
        kf_avatar(v,i,r.x+1,r.y+1,r.w-2,1);
        kf_box(v,r.x,r.y+r.h-3,r.w,3,stage_colors[i/KF_CREW],255);
        if (g->save.clears&(1u<<i)) kw_star(v,r.x+10,r.y+11,10,GOLD,255);
        if (fixed || focus) {
            kf_slab(v,r.x,r.y+r.h-19,38,19,5,color,255);
            kf_type(v,ALIGN_LEFT,r.x+3,r.y+r.h-15,11,INK,
                    focus?kw_side(g,g->choosing):"P1");
        }
    }
    kf_slab(v,273,450,401,38,11,INK,248);
    kf_type(v,CENTER,480,461,16,SUN,kf_worlds[current/KF_CREW]);
    footer(v,g->choosing?"Choose your opponent":"Choose your wrestler",
           "Enter   Lock in       Esc   Back");
}

static void venue(kf_paint *v,const kw_game *g)
{
    scene(v,g->stage);
    heading(v,"Choose arena",game_modes[g->mode]);
    for (int i=0;i<KW_STAGES;++i) {
        kw_rect r=kw_tile(VENUE,i);
        bool focus=i==g->stage;
        unsigned c=focus?GOLD:0x485476;
        kf_box(v,r.x-3,r.y-3,r.w+6,r.h+6,c,255);
        sr_canvas_set_clip(&v->canvas,r.x,r.y,r.w,r.h);
        kf_stamp(v,kilix_asset_atlas_cell(v->art+KF_COUNT+i,0,0),
                 r.x,r.y-24,r.w,170,1,255,INK,focus?0:84);
        kf_slab(v,r.x-31,r.y+46,257,42,19,INK,231);
        kf_slab(v,r.x+225,r.y+46,8,42,19,stage_colors[i],255);
        kw_fit(v,ALIGN_LEFT,r.x+15,r.y+57,20,203,focus?SUN:PEARL,venues[i]);
        sr_canvas_reset_clip(&v->canvas);
        if (focus) kf_type(v,CENTER,r.x-23,r.y+30,27,SUN,">");
    }
    panel(v,612,91,292,379,stage_colors[g->stage]);
    kw_fit(v,CENTER,758,116,19,268,PEARL,kf_worlds[g->stage]);
    for (int i=0;i<2;++i) {
        int x=627+i*142;
        kf_slab(v,x,156,110,111,10,team_colors[i],138);
        kf_avatar(v,g->pick[i],x+6,157,110,i?-1:1);
        kw_fit(v,CENTER,x+59,276,15,130,team_colors[i],kf_cast[g->pick[i]].name);
    }
    kf_head(v,CENTER,755,203,23,SUN,"VS");
    bool gym=g->mode==PRACTICE;
    kf_slab(v,622,311,259,61,13,INK,245);
    kf_type(v,CENTER,758,318,12,MUTED,gym?"Open gym":"Match rules");
    kw_fit(v,CENTER,756,340,19,209,SUN,gym?"No time limit":rules[g->rule]);
    if (!gym) {
        kf_type(v,CENTER,644,339,19,PEARL,"<");
        kf_type(v,CENTER,871,339,19,PEARL,">");
    }
    const char *descriptions[]={"Pin or submission","Win two falls","Most falls wins"};
    kf_head(v,CENTER,758,398,16,PEARL,gym?"Seven practice drills":descriptions[g->rule]);
    kf_type(v,CENTER,758,433,14,MUTED,gym?"M   Cycle partner":"Left / Right   Rules");
    footer(v,"Up / Down   Arena","Enter   Start       Esc   Back");
}

static void faceoff(kf_paint *v,const kw_game *g)
{
    int stage=g->match.stage;
    scene(v,stage);
    kf_slab(v,-64,0,488,508,122,0x9e1422,111);
    kf_slab(v,430,0,601,508,128,0x024f9a,113);
    kf_slab(v,418,0,7,508,129,SUN,255);
    kf_slab(v,432,0,4,508,129,PEARL,171);
    kw_logo(v,387,13,189);
    int shift=v->motion?kf_clamp(25-g->age,0,25):0;
    for (int i=0;i<2;++i) {
        int x=i?731:229,id=g->pick[i],d=i?-1:1;
        kf_glow(v,x,278,179,team_colors[i],107);
        kw_body(v,id,STANCE,d,x-d*shift*shift/3,393,302,255,team_colors[i],
                i && id==g->pick[0]?68:0);
        kf_slab(v,x-228,378,443,97,18,INK,245);
        kf_slab(v,x-219,378,438,4,2,team_colors[i],255);
        kw_fit(v,CENTER,x,391,32,399,team_colors[i],kf_cast[id].name);
        kw_fit(v,CENTER,x,442,16,394,PEARL,wrestlers[id].line);
    }
    kf_disc(v,480,259,57,INK,245);
    sr_ring(&v->canvas,480,259,51,4,GOLD,1.f);
    kf_head(v,CENTER,476,235,45,SUN,"VS");
    char label[64];
    if (g->mode==TOUR)
        (void)snprintf(label,sizeof label,"%s    /    Match %d of %d",
                       game_modes[g->mode],g->run.leg+1,TOUR_STOPS);
    else (void)snprintf(label,sizeof label,"%s    /    %s",game_modes[g->mode],
                        rules[g->match.rule]);
    footer(v,label,venues[stage]);
}

static void results(kf_paint *v,const kw_game *g)
{
    const kw_match *m=&g->match;
    int winner=m->winner,side=winner<0?0:winner;
    const kw_fighter *p=&m->p[side];
    int id=p->id;
    bool champ=kw_champion(g);
    unsigned c=champ?GOLD:team_colors[side];
    scene(v,m->stage);
    kf_slab(v,-180,0,549,540,169,c,52);
    kf_glow(v,227,287,196,c,126);
    kw_body(v,id,winner<0?KNEEL:BELT,1,238,469,361,255,0,0);
    if (champ && v->motion) kw_confetti(v,v->tick);
    char title_text[72],context[72],line[90];
    (void)snprintf(title_text,sizeof title_text,"%s %s",
                   winner<0?"Time limit":kf_cast[id].name,
                   winner<0?"draw":champ?"takes gold":"wins");
    const char *method=m->reason==DRAW?"Draw":m->reason==PINFALL?"Pinfall":
                       m->reason==TAP_OUT?"Submission":"Decision";
    if (g->mode==TOUR)
        (void)snprintf(context,sizeof context,"Tour %d / %d    %s",g->run.leg+1,TOUR_STOPS,method);
    else (void)snprintf(context,sizeof context,"%s    /    %d - %d",
                        method,m->scores[0],m->scores[1]);
    heading(v,title_text,context);
    panel(v,484,100,425,193,c);
    if (champ && g->rank>=0)
        (void)snprintf(line,sizeof line,"World champion    /    Rank %d",g->rank+1);
    else (void)snprintf(line,sizeof line,"%s",champ?"World champion":"Match report");
    kw_fit(v,CENTER,696,121,20,389,c,line);
    const char *stats[]={"Throws","Reversals","Escapes",p->submissions?"Falls":"Pins"};
    int values[]={p->throws,p->reversals,p->escapes,p->pins+p->submissions};
    for (int k=0;k<4;++k) {
        int x=554+k*97;
        kf_number(line,sizeof line,values[k]);
        kf_type(v,CENTER,x,164,25,PEARL,line);
        kw_fit(v,CENTER,x,198,12,86,MUTED,stats[k]);
    }
    if (g->mode==TOUR) {
        if (winner==0) (void)snprintf(line,sizeof line,"+%d      Total   %d",g->earned,g->run.score);
        else (void)snprintf(line,sizeof line,"Retries  %d     Total  %d",g->run.continues,g->run.score);
    } else (void)snprintf(line,sizeof line,"Set      P1   %d    -    %d   %s",
                           g->wins[0],g->wins[1],kw_side(g,1));
    kf_slab(v,503,233,373,42,9,INK,238);
    kw_fit(v,CENTER,695,245,18,359,SUN,line);
    buttons(v,g);
    if (champ) {
        kf_box(v,0,501,KF_W,39,INK,255);
        kw_fit(v,CENTER,480,513,15,918,SUN,wrestlers[id].ending);
    } else footer(v,g->mode==TOUR?"Championship tour":venues[m->stage],
                  "Enter   Select       Esc   Main menu");
}

static void options(kf_paint *v,const kw_game *g)
{
    scene(v,1);
    heading(v,"Settings","Kilix Wrestling");
    buttons(v,g);
    for (int i=0;i<SETTINGS;++i) {
        kw_rect r=kw_tile(OPTIONS,i);
        unsigned c=i==g->cursor?INK:SKY;
        int n=g->save.setting[i];
        char text[32];
        if (i==SKILL) (void)snprintf(text,sizeof text,"%s",difficulties[n]);
        else if (i==CLOCK) (void)snprintf(text,sizeof text,"%d sec",seconds[n]);
        else if (i==MUSIC || i==EFFECTS) {
            for (int j=0;j<10;++j)
                kf_slab(v,489+j*11,r.y+15,8,14,3,c,j<n?247:54);
            (void)snprintf(text,sizeof text,"%d",n);
        } else (void)snprintf(text,sizeof text,"%s",n?"On":"Off");
        kf_type(v,CENTER,643,r.y+12,18,c,text);
        kf_type(v,CENTER,531,r.y+12,18,c,i==MUSIC || i==EFFECTS?"":"<");
        kf_type(v,CENTER,743,r.y+12,18,c,">");
    }
    kf_slab(v,145,464,655,28,8,INK,242);
    kw_fit(v,CENTER,480,471,14,637,MUTED,
           "Match time and tour skill apply when starting a new match or tour.");
    footer(v,"Up / Down   Choose     Left / Right   Adjust","Esc   Back");
}

static void guide(kf_paint *v,const kw_game *g)
{
    static const char *const topics[]={"Ringside controls","Lock up","Three count",
                                       "Submission","Ways to win"};
    static const char *const pages[][7][2]={
        {{"WASD / Arrows","Move left, right, toward or away. Double tap to run."},
         {"F / J","Strike. Tap three times for a combo. Run for a clothesline."},
         {"G / K","Grab a standing rival or cover a grounded rival."},
         {"H / L","Dropkick. Use it in a corner for a top rope splash."},
         {"R / I","Hold to guard. Tap just before contact to counter."},
         {"Full hype","Press H or L up close to perform your finisher."},
         {"Gamepad","Stick or pad to move. Face buttons follow the order above."}},
        {{"Get close","Match their depth, then press G or K. Grabs beat a held guard."},
         {"G / K again","Body slam. Waiting also triggers a slam."},
         {"Up + grab","Suplex. Toss them behind you to swap sides."},
         {"Down + grab","Power bomb. Big damage with a longer reversal window."},
         {"H / L","Irish whip. Aim at a rope and catch them on the rebound."},
         {"F / J","Knee smash. Follow it up while they stagger."},
         {"R / I","Defend in the green. As holder, spend full hype to finish."}},
        {{"Wear them out","Throws and combos lower stamina. Win by holding a pin."},
         {"G / K","Stand beside a downed rival and cover them."},
         {"Down + grab","Pull them in before pinning to prevent a rope break."},
         {"F / J","Over a downed rival, add an elbow drop before the pin."},
         {"Kick out","If pinned, tap your strike button in the green zone."},
         {"Three chances","One try per count. Lower stamina means a smaller target."},
         {"Rope break","A cover by the ropes ends early. Pull them toward center."}},
        {{"H / L","Beside a downed rival, start a submission hold."},
         {"Down + H / L","Pull them away from the ropes first."},
         {"Both players","Tap the direction shown. Use WASD or the arrows."},
         {"Four beats","Each direction appears once. One answer per beat."},
         {"Tighten","Fill the bar with your color to force a tap out."},
         {"Escape","Keep their color from filling the bar for four beats."},
         {"Stamina","A tired rival is easier to submit. Perfect defense always escapes."}},
        {{"One fall","Win by pin or submission. At time, stamina decides."},
         {"Best of three","Take two falls. Each fall starts with a fresh clock."},
         {"Iron match","Score more falls than your rival before the bell."},
         {"Championship","Defeat five challengers. A loss costs ten percent of your score."},
         {"Practice","M changes dummy. V shows reach. T resets the ring."},
         {"Pad shortcuts","Start pauses. The bumpers switch dummy and reset in practice."},
         {"Menus","Esc or P pauses. To quit, choose Main menu, then Exit."}}
    };
    _Static_assert(sizeof pages/sizeof *pages==GUIDE_PAGES,"guide count");
    _Static_assert(sizeof topics/sizeof *topics==GUIDE_PAGES,"topic count");
    scene(v,g->page%KW_STAGES);
    char title_text[44];
    (void)snprintf(title_text,sizeof title_text,"How to play     %d / %d",g->page+1,GUIDE_PAGES);
    heading(v,topics[g->page],title_text);
    for (int i=0;i<7;++i) {
        int y=100+i*54;
        kf_slab(v,43,y,860,48,13,i%2?NAVY:INK,244);
        kf_slab(v,48,y+5,4,38,12,i==0?SUN:SKY,245);
        kw_fit(v,ALIGN_LEFT,76,y+15,17,185,SUN,pages[g->page][i][0]);
        kw_fit(v,ALIGN_LEFT,271,y+16,16,613,PEARL,pages[g->page][i][1]);
    }
    footer(v,"Arrows   Page       Enter   Next","Esc   Back");
}

static void trophy_room(kf_paint *v,const kw_game *g)
{
    scene(v,3);
    heading(v,"Trophy room","Championship records");
    panel(v,43,100,498,373,GOLD);
    for (int i=0;i<KW_SCORES;++i) {
        int y=122+i*44;
        char text[48];
        kf_slab(v,56,y,468,36,9,INK,211);
        kf_number(text,sizeof text,i+1);
        kf_type(v,CENTER,81,y+9,18,GOLD,text);
        if (i>=g->save.records.count) {
            kf_type(v,ALIGN_LEFT,111,y+11,14,MUTED,i==0?"Win a championship to place":"-");
            continue;
        }
        const kilix_score_entry *e=&g->save.records.entries[i];
        int id=(int)e->detail;
        kw_fit(v,ALIGN_LEFT,111,y+9,17,185,PEARL,kf_cast[id].name);
        kf_type(v,ALIGN_LEFT,311,y+11,13,MUTED,difficulties[e->stamp]);
        (void)snprintf(text,sizeof text,"%" PRIu64,e->score);
        kf_type(v,ALIGN_RIGHT,505,y+9,18,SUN,text);
    }
    panel(v,573,100,342,373,P2);
    kf_head(v,CENTER,744,125,16,SKY,"Title holders");
    for (int i=0;i<KF_COUNT;++i) {
        int x=594+61*(i%5),y=157+55*(i/5);
        bool won=(g->save.clears&(1u<<i))!=0;
        kf_box(v,x,y,52,51,won?GOLD:INK,244);
        kf_avatar(v,i,x+1,y+1,49,1);
        if (won) kw_star(v,x+5,y+5,9,SUN,255);
        else kf_box(v,x,y,52,51,INK,141);
    }
    const unsigned counters[]={g->save.victories,g->save.pins,g->save.reversals};
    const char *stat[]={"P1 wins","P1 pins","Reversals"};
    for (int i=0;i<3;++i) {
        char n[32];
        (void)snprintf(n,sizeof n,"%u",counters[i]);
        int x=639+i*104;
        kw_fit(v,CENTER,x,394,21,96,PEARL,n);
        kw_fit(v,CENTER,x,431,13,93,MUTED,stat[i]);
    }
    footer(v,"Win gold with all twenty","Enter   Main menu");
}

static void resume_tour(kf_paint *v,const kw_game *g)
{
    const kw_run *run=&g->save.resume;
    scene(v,run->hero/KF_CREW);
    heading(v,"Championship","Tour in progress");
    kw_body(v,run->hero,STANCE,1,165,459,263,255,0,0);
    kw_body(v,run->route[run->leg],STANCE,-1,795,459,263,255,0,0);
    panel(v,294,110,372,316,GOLD);
    kw_fit(v,CENTER,480,139,25,334,PEARL,kf_cast[run->hero].name);
    char label[64];
    (void)snprintf(label,sizeof label,"Match %d of %d   /   %s",run->leg+1,TOUR_STOPS,
                   difficulties[run->difficulty]);
    kf_head(v,CENTER,480,184,17,SUN,label);
    (void)snprintf(label,sizeof label,"%d points",run->score);
    kf_head(v,CENTER,480,214,16,SKY,label);
    buttons(v,g);
    footer(v,"A new tour replaces the save at the opening bell.","Enter   Select");
}

void kw_menus(kf_paint *v,const kw_game *g)
{
    switch(g->screen) {
    case TITLE: title(v,g); break;
    case CONTINUE_TOUR: resume_tour(v,g); break;
    case REPLACE_TOUR:
        scene(v,g->save.resume.hero/KF_CREW);
        panel(v,187,123,586,278,GOLD);
        kf_head(v,CENTER,480,155,30,SUN,"Start a new tour?");
        kw_fit(v,CENTER,480,215,16,536,PEARL,"The opening bell will replace your saved tour.");
        buttons(v,g);
        footer(v,"Esc   Cancel","Enter   Select");
        break;
    case PICK: select_screen(v,g); break;
    case VENUE: venue(v,g); break;
    case FACEOFF: faceoff(v,g); break;
    case RESULT: results(v,g); break;
    case OPTIONS: options(v,g); break;
    case GUIDE: guide(v,g); break;
    case TROPHIES: trophy_room(v,g); break;
    case PAUSED:
        kf_box(v,0,0,KF_W,KF_H,INK,157);
        panel(v,287,98,386,342,GOLD);
        kf_head(v,CENTER,480,126,29,SUN,"Time out");
        buttons(v,g);
        footer(v,"Esc / P   Resume     F1   How to play","Enter   Select");
        break;
    default: break;
    }
}
