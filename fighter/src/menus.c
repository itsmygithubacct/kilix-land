#include "paint.h"

#include <inttypes.h>
#include <stdio.h>

enum { GRID_X=265, GRID_Y=106, GRID_W=86, GRID_H=86,
       MAP_X=32, MAP_Y=355, MAP_W=224, MAP_H=134 };

typedef struct menu_area { int x,y,w,h; } menu_area;

static const char *const modes[]={"Arcade","Versus CPU","Local versus","Training"};

static menu_area menu(const kf_arcade *a)
{
    switch(a->screen) {
    case TITLE: return (menu_area){42,213,253,34};
    case BREAK: return (menu_area){337,197,286,43};
    case LEAVE_RUN: return (menu_area){320,270,320,46};
    case RESULTS: return (menu_area){515,323,366,46};
    case OPTIONS: return (menu_area){214,140,532,51};
    default: return (menu_area){0};
    }
}

int kf_cursor_at(const kf_arcade *a,int x,int y)
{
    if (a->screen==SELECT) {
        x-=GRID_X;
        y-=GRID_Y;
        if (x>=0 && x<KF_CREW*GRID_W && y>=0 && y<KF_WORLDS*GRID_H)
            return y/GRID_H*KF_CREW+x/GRID_W;
    } else if (a->screen==STAGES) {
        x-=MAP_X;
        y-=MAP_Y;
        if (x>=0 && x<KF_WORLDS*MAP_W && y>=0 && y<MAP_H) return x/MAP_W;
    } else {
        menu_area r=menu(a);
        if (r.h && x>=r.x && x<r.x+r.w && y>=r.y &&
            y<r.y+kf_menu_count(a)*r.h)
            return (y-r.y)/r.h;
    }
    return -1;
}

static void footer(kf_paint *v,const char *left,const char *right)
{
    kf_box(v,0,506,KF_W,34,INK,239);
    kf_slab(v,19,517,6,13,4,GOLD,255);
    kf_type(v,ALIGN_LEFT,37,517,13,IVORY,left);
    kf_type(v,ALIGN_RIGHT,936,517,13,GOLD,right);
}

static void header(kf_paint *v,const char *name,const char *aside)
{
    kf_slab(v,-20,15,430,59,22,INK,227);
    kf_slab(v,-15,18,33,53,17,P1,255);
    kf_head(v,ALIGN_LEFT,48,25,36,IVORY,name);
    if (aside) {
        kf_slab(v,678,25,316,37,12,INK,227);
        kf_type(v,ALIGN_RIGHT,922,35,17,GOLD,aside);
    }
}

static void backdrop(kf_paint *v,int stage)
{
    kf_scene(v,stage,0,0);
    kf_box(v,0,0,KF_W,KF_H,INK,200);
    for(int i=-2;i<=8;++i)
        kf_slab(v,145*i-45,-1,67,KF_H+1,211,0x243d7d,29);
    kf_slab(v,-60,453,675,8,12,P1,115);
    kf_slab(v,355,82,688,3,7,P2,119);
    for(int i=0;i<10;++i) {
        kf_slab(v,6+i*14,465,7,17,9,P1,109);
        kf_slab(v,810+i*14,56,7,17,9,P2,116);
    }
}

static void choices(kf_paint *v,const kf_arcade *a)
{
    menu_area r=menu(a);
    for (int i=0;i<kf_menu_count(a);++i) {
        bool hot=a->cursor==i;
        int y=r.y+i*r.h,h=r.h-14;
        if (a->screen==RESULTS) h=27;
        if (a->screen==BREAK) h=21;
        int top=y+(r.h-h)/2;
        if (hot) {
            kf_stripe(v,r.x-4,y,r.w-13,r.h-1,GOLD);
            kf_type(v,ALIGN_LEFT,r.x+11,top+2,h-5,INK,">");
            kf_type(v,ALIGN_LEFT,r.x+36,top-1,h+1,INK,kf_menu_item(a,i));
        } else {
            kf_head(v,ALIGN_LEFT,r.x+33,top+1,h-1,IVORY,kf_menu_item(a,i));
        }
    }
}

static void title(kf_paint *v,const kf_arcade *a)
{
    kf_scene(v,KF_WORLDS,0,0);
    if (v->motion) {
        uint32_t rnd=87;
        for (int i=0;i<39;++i) {
            int x=(int)(kf_random(&rnd)%960u);
            int y=530-(int)((kf_random(&rnd)+a->tick*(unsigned)(i%3+1)/2u)%565u);
            kf_slab(v,x,y,2+i%2,2+i%3,5,i%4?GOLD:P1,115);
        }
    }
    kf_stamp(v,kilix_asset_atlas_cell(v->art+KF_LOGO,0,0),15,12,406,193,1,255,0,0);
    choices(v,a);
    footer(v,"ARROWS / WASD    MOVE       ENTER    SELECT","F1    MOVE LIST");
}

static int breathe(const kf_paint *v,int id)
{
    if (!v->motion) return 0;
    int t=(int)((v->tick+(unsigned)id*7u)%64u);
    return (t<32?t:64-t)/6;
}

static void profile(kf_paint *v,const kf_arcade *a,int side,int id)
{
    const kf_profile *c=kf_cast+id;
    int x=side?830:130;
    unsigned col=side?P2:P1;
    const char *role=!side?"Player 1":a->mode==ARCADE?"Final rival":
        a->mode==TRAINING?"Partner":a->mode==LOCAL?"Player 2":"CPU";
    bool active=a->choosing==side;
    kf_slab(v,x-89,102,170,26,8,active?col:INK,240);
    kf_type(v,CENTER,x,108,14,active?INK:col,role);
    kf_glow(v,x,273,153,c->color,74);
    sr_fill_ellipse(&v->canvas,(float)x,379,106,12,INK,.73f);
    kf_sprite(v,id,READY,side?-1:1,x,379,231+breathe(v,id),255,0,0);
    kf_slab(v,x-121,390,236,97,9,INK,229);
    kf_type(v,CENTER,x,398,21,IVORY,c->name);
    kf_type(v,CENTER,x,428,12,MUTED,c->style);
    kf_type(v,CENTER,x,453,15,c->color,c->special);
    kf_type(v,CENTER,x,473,10,IVORY,kf_arts[c->skill]);
}

static void select_screen(kf_paint *v,const kf_arcade *a)
{
    int current=a->pick[a->choosing];
    int rival=current/KF_CREW*KF_CREW+(current%KF_CREW==4?0:4);
    int two=a->mode==ARCADE?rival:a->pick[1];
    kf_scene(v,current/KF_CREW,0,0);
    kf_box(v,0,0,KF_W,KF_H,INK,143);
    kf_slab(v,-182,0,395,504,95,0x500818,127);
    kf_slab(v,724,0,432,504,-86,0x003567,133);
    kf_slab(v,241,0,440,506,42,INK,170);
    header(v,"Select fighter",modes[a->mode]);
    profile(v,a,0,a->pick[0]);
    profile(v,a,1,two);
    for (int i=0;i<KF_COUNT;++i) {
        unsigned col=kf_cast[i].color;
        int x=GRID_X+i%KF_CREW*GRID_W;
        int y=GRID_Y+i/KF_CREW*GRID_H;
        int size=GRID_W-6;
        bool picked=i==a->pick[0] && a->choosing;
        bool active=i==current;
        bool boss=i%KF_CREW==4;
        kf_box(v,x+3,y+3,size,size,boss?0x49243a:0x14304a,255);
        kf_slab(v,x+4,y+5,29,size-5,47,col,72);
        kf_box(v,x+3,y+size-1,size,4,boss?P1:col,202);
        kf_avatar(v,i,x+4,y+3,size-2,1);
        if (a->save.clears&(1u<<i)) kf_slab(v,x+9,y+9,8,10,3,GOLD,255);
        if (active || picked) {
            unsigned edge=active && a->choosing?P2:P1;
            sr_stroke_rect(&v->canvas,(float)(x+1),(float)(y+1),84,84,4,edge,1);
            if (active) sr_stroke_rect(&v->canvas,(float)(x+5),(float)(y+5),76,76,2,IVORY,1);
            kf_slab(v,x+4,y+64,31,18,5,edge,255);
            kf_type(v,ALIGN_LEFT,x+10,y+67,12,INK,
                    active && picked?"1+2":picked || !a->choosing?"P1":a->mode==LOCAL?"P2":"CPU");
        }
    }
    kf_slab(v,291,457,366,32,10,INK,214);
    kf_type(v,CENTER,480,465,15,GOLD,kf_worlds[current/KF_CREW]);
    const char *prompt=a->mode==ARCADE?"Choose your fighter":!a->choosing?"Choose player 1":
        a->mode==LOCAL?"Choose player 2":a->mode==TRAINING?"Choose a partner":"Choose your opponent";
    footer(v,prompt,"ARROWS    BROWSE      ENTER    LOCK IN      ESC    BACK");
}

static void stages(kf_paint *v,const kf_arcade *a)
{
    int stage=a->stage;
    kf_scene(v,stage,0,0);
    header(v,"Select stage",modes[a->mode]);
    kf_slab(v,-22,251,484,80,22,INK,227);
    kf_type(v,ALIGN_LEFT,44,263,30,IVORY,kf_stages[stage]);
    kf_type(v,ALIGN_LEFT,44,302,15,GOLD,kf_worlds[stage]);
    kf_box(v,0,345,KF_W,161,INK,191);
    for(int j=0;j<KF_WORLDS;++j) {
        int x=MAP_X+j*MAP_W+5,y=MAP_Y+6;
        bool hot=stage==j;
        kf_box(v,x-4,y-4,220,129,hot?GOLD:0x425472,255);
        kilix_asset_region art=kilix_asset_atlas_cell(v->art+KF_COUNT+j,0,0);
        kf_stamp(v,art,x,y,212,121,1,255,INK,hot?0:78);
        kf_box(v,x,y+92,212,29,hot?GOLD:INK,hot?255:223);
        kf_type(v,CENTER,x+106,y+99,15,hot?INK:IVORY,kf_stages[j]);
    }
    footer(v,"LEFT / RIGHT    BROWSE","ENTER    FIGHT      ESC    BACK");
}

static void faceoff(kf_paint *v,const kf_arcade *a)
{
    kf_scene(v,a->stage,0,0);
    kf_box(v,0,0,KF_W,KF_H,INK,123);
    kf_slab(v,-155,-1,565,543,140,0x6e0f17,148);
    kf_slab(v,413,-1,585,543,140,0x032560,154);
    kf_slab(v,402,-1,12,543,140,IVORY,245);
    for (int i=0;i<2;++i) {
        int dir=i?-1:1,x=i?725:234,id=a->pick[i];
        int offset=v->motion?kf_clamp(15-a->age,0,15):0;
        kf_glow(v,x,235,210,kf_cast[id].color,86);
        kf_sprite(v,id,READY,dir,x-dir*offset*offset,429,358,255,0,0);
        kf_slab(v,x-200,408,390,77,18,INK,229);
        kf_head(v,CENTER,x,419,27,i?P2:0xff8262,kf_cast[id].name);
        kf_caption(v,CENTER,x,457,IVORY,kf_cast[id].line);
    }
    kf_stripe(v,382,202,155,104,INK);
    kf_head(v,CENTER,480,214,82,GOLD,"VS");
    char text[64];
    if (a->mode==ARCADE) snprintf(text,sizeof text,"Arcade    %d / %d    %s",a->leg+1,KF_LADDER,
                                  kf_difficulties[a->difficulty]);
    else snprintf(text,sizeof text,"%s",modes[a->mode]);
    kf_slab(v,311,14,320,47,15,INK,243);
    kf_type(v,CENTER,480,26,21,IVORY,kf_stages[a->stage]);
    footer(v,text,"ENTER    SKIP      ESC    BACK");
    kf_box(v,0,502,KF_W*a->age/KF_MATCH_INTRO,4,GOLD,255);
}

static void paused(kf_paint *v,const kf_arcade *a)
{
    kf_box(v,0,0,KF_W,KF_H,INK,166);
    kf_slab(v,278,95,362,353,38,INK,214);
    kf_slab(v,327,176,309,3,5,P1,255);
    kf_type(v,CENTER,480,118,42,IVORY,"Paused");
    choices(v,a);
    footer(v,modes[a->mode],"P    RESUME      ENTER    SELECT");
}

static void results(kf_paint *v,const kf_arcade *a)
{
    const kf_bout *b=&a->bout;
    int winner=b->result,id=a->pick[winner];
    const kf_profile *c=kf_cast+id;
    bool arcade=a->mode==ARCADE;
    bool clear=arcade && !winner && a->leg==KF_LADDER-1;
    const char *outcome=a->mode==LOCAL?(winner?"Player 2 wins":"Player 1 wins"):
        winner?"Defeat":clear?"Arcade clear":"Victory";
    kf_scene(v,a->stage,0,0);
    kf_box(v,0,0,KF_W,KF_H,INK,129);
    kf_slab(v,355,0,689,KF_H,131,INK,219);
    kf_slab(v,343,0,8,KF_H,131,winner?P2:P1,234);
    kf_glow(v,222,246,234,c->color,128);
    kf_sprite(v,id,WIN,1,212,444,366+breathe(v,id),255,0,0);
    kf_stripe(v,21,424,331,46,INK);
    kf_head(v,CENTER,194,434,25,c->color,c->name);
    kf_head(v,ALIGN_LEFT,515,56,47,clear?GOLD:IVORY,outcome);
    char text[96];
    snprintf(text,sizeof text,"%u - %u     /     BEST COMBO   %d",
             b->rounds.wins[0],b->rounds.wins[1],b->p[winner].best_combo);
    kf_type(v,ALIGN_LEFT,518,128,17,GOLD,text);
    kf_slab(v,509,163,386,3,5,0x547198,245);
    if (arcade) {
        snprintf(text,sizeof text,"SCORE    %06d    +%d",a->score,a->earned);
        kf_type(v,ALIGN_LEFT,518,188,21,IVORY,text);
        if (clear) {
            if (a->rank>=0) snprintf(text,sizeof text,"Arcade record   /   Rank %d",a->rank+1);
            else snprintf(text,sizeof text,"All five challengers down");
        } else if (winner) snprintf(text,sizeof text,"Continues   %d    /    25%% deducted",a->continues);
        else snprintf(text,sizeof text,"Next   /   %s",kf_cast[a->route[a->leg+1]].name);
        kf_type(v,ALIGN_LEFT,518,232,15,c->color,text);
        if (clear) kf_caption(v,ALIGN_LEFT,518,266,MUTED,"Five matches won");
    } else {
        snprintf(text,sizeof text,"SETS    %d - %d",a->wins[0],a->wins[1]);
        kf_type(v,ALIGN_LEFT,518,188,21,IVORY,text);
        kf_caption(v,ALIGN_LEFT,518,230,c->color,c->line);
    }
    choices(v,a);
    footer(v,clear?c->ending:kf_stages[a->stage],"ENTER    SELECT");
}

static void settings(kf_paint *v,const kf_arcade *a)
{
    backdrop(v,1);
    header(v,"Options",a->save_error?"Session only":"Kilix Fighter");
    menu_area r=menu(a);
    kf_slab(v,r.x-66,111,r.w+87,360,39,INK,224);
    for(int i=0;i<=SETTINGS;++i) {
        char s[48];
        bool hot=a->cursor==i;
        int y=r.y+r.h*i;
        if (hot) kf_stripe(v,r.x-6,y,r.w-5,41,GOLD);
        kf_type(v,ALIGN_LEFT,r.x+21,y+10,20,hot?INK:IVORY,kf_menu_item(a,i));
        if (i==SETTINGS) continue;
        int n=a->save.setting[i];
        if (i==DIFFICULTY) snprintf(s,sizeof s,"%s",kf_difficulties[n]);
        else if (i==TIME_LIMIT) snprintf(s,sizeof s,"%d SEC",kf_seconds[n]);
        else if (i==MOTION) snprintf(s,sizeof s,"%s",n?"Full":"Reduced");
        else snprintf(s,sizeof s,"%d%%",n*10);
        kf_type(v,CENTER,611,y+10,19,hot?INK:P2,s);
        kf_type(v,CENTER,513,y+12,16,hot?INK:IVORY,"<");
        kf_type(v,CENTER,708,y+12,16,hot?INK:IVORY,">");
    }
    footer(v,"UP / DOWN    CHOOSE      LEFT / RIGHT    ADJUST","ESC    BACK");
}

static void records(kf_paint *v,const kf_arcade *a)
{
    backdrop(v,0);
    int n=0;
    for (int i=0;i<KF_COUNT;++i) if (a->save.clears & (1u<<i)) ++n;
    char text[48];
    snprintf(text,sizeof text,"CLEARED    %d / %d",n,KF_COUNT);
    header(v,"Arcade records",text);
    const kilix_score_table *table=&a->save.table;
    if (!table->count) {
        for (int i=3;i>=0;--i) {
            int id=i*KF_CREW;
            kf_sprite(v,id,READY,i>1?-1:1,197+i*190,364,218+breathe(v,id),255,0,0);
        }
        kf_stripe(v,219,353,504,56,INK);
        kf_type(v,CENTER,480,369,24,GOLD,"No clears yet");
        kf_caption(v,CENTER,480,424,IVORY,"Win the five-match Arcade circuit to claim a spot.");
    } else for(unsigned j=0;j<table->count;++j) {
        const kilix_score_entry *e=table->entries+j;
        int y=112+(int)j*47;
        kf_slab(v,144,y,657,43,10,INK,211);
        kf_number(text,sizeof text,(int)j+1);
        kf_type(v,CENTER,182,y+12,19,GOLD,text);
        kf_avatar(v,(int)e->detail,211,y,43,1);
        kf_type(v,ALIGN_LEFT,277,y+13,17,j?IVORY:GOLD,kf_cast[e->detail].name);
        kf_type(v,ALIGN_LEFT,496,y+14,14,MUTED,kf_difficulties[e->stamp]);
        snprintf(text,sizeof text,"%06" PRIu64,e->score);
        kf_type(v,ALIGN_RIGHT,763,y+12,19,P2,text);
    }
    footer(v,"Best eight arcade clears","ESC    BACK");
}

typedef struct lesson { const char *title,*detail; } lesson;

static void guide(kf_paint *v,const kf_arcade *a)
{
    static const lesson pages[3][8]={
        {
            {"Movement","P1   WASD        P2   Arrows        Pad   Stick or D-pad"},
            {"Hand","P1   F           P2   J             Pad   A"},
            {"Foot","P1   G           P2   K             Pad   B"},
            {"Signature","P1   H           P2   L             Pad   X"},
            {"Guard","P1   R           P2   I             Pad   Y"},
            {"Pause","P or Esc / Start. Press F1 in a fight for this guide."},
            {"Menus","Enter or Hand to choose. Esc or Foot to return. Q quits."},
            {"Local versus","One keyboard or two pads. Solo accepts either layout."}
        },{
            {"Movement","Up jumps. Down crouches. Tap a direction twice to dash."},
            {"Hand","Jab. Forward + Hand for a cross. Down + Hand to launch."},
            {"Foot","Side kick. Down + Foot sweeps. Jump + Foot flies."},
            {"Throw","Hand + Foot together, up close. Beats a held guard."},
            {"High guard","Hold Guard or move away. Stops overheads, misses lows."},
            {"Low guard","Down + Guard stops sweeps. Air attacks beat low guard."},
            {"Parry","Tap Guard just before contact to refill your guard."},
            {"Guard break","The thin bar under life drains with each blocked hit."}
        },{
            {"Combo","Try Hand, Foot, Signature. Tap as each strike lands."},
            {"Signature","Each fighter has a special move. Watch for READY."},
            {"Super","At full power, Signature spends the meter for a super."},
            {"Match","Win two rounds. Time compares remaining life percent."},
            {"Arcade","Five matches. A continue keeps 75% of your points."},
            {"Training","M / LB cycles stand, high guard, low guard and CPU."},
            {"Show boxes","V / Back shows hurt, attack and projectile regions."},
            {"Reset","T / RB restarts training. Idle refills life and power."}
        }
    };
    static const char *const title[]={"Controls","Moves","Combos and play"};
    char text[32];
    snprintf(text,sizeof text,"MOVE LIST    %d / 3",a->page+1);
    backdrop(v,2);
    header(v,title[a->page],text);
    for(int j=0;j<8;++j) {
        const lesson *row=pages[a->page]+j;
        int y=108+j*47;
        kf_slab(v,71,y,806,43,12,INK,j%2?205:235);
        kf_type(v,ALIGN_LEFT,98,y+12,17,j%2?P2:GOLD,row->title);
        kf_caption(v,ALIGN_LEFT,311,y+13,IVORY,row->detail);
    }
    footer(v,"LEFT / RIGHT    PAGE","ENTER    NEXT      ESC    BACK");
}

void kf_menus(kf_paint *v,const kf_arcade *a)
{
    switch(a->screen) {
    case TITLE: title(v,a); break;
    case SELECT: select_screen(v,a); break;
    case STAGES: stages(v,a); break;
    case FACEOFF: faceoff(v,a); break;
    case BREAK: paused(v,a); break;
    case RESULTS: results(v,a); break;
    case LEAVE_RUN:
        backdrop(v,a->stage);
        kf_box(v,182,137,596,264,INK,235);
        kf_head(v,CENTER,480,169,34,GOLD,"Leave Arcade?");
        kf_type(v,CENTER,480,226,16,IVORY,"Your current run and score will be lost.");
        choices(v,a);
        footer(v,"Esc    Cancel","Enter    Select");
        break;
    case GUIDE: guide(v,a); break;
    case OPTIONS: settings(v,a); break;
    case RECORDS: records(v,a); break;
    default: break;
    }
}
