#include "draw.h"

#include <stdio.h>
#include <string.h>

bool kw_paint_init(kf_paint *v,const char *root,const char *fighter_root)
{
    static const kc_theme wrestling={
        "kilix-wrestling",{"foundry","grid","spire","orbit","title","logo","referee"},342,NULL
    };
    if (!fighter_root || !kc_paint_init(v,root,&wrestling,fighter_root)) return false;
    if (sr_canvas_init(&v->layer,KF_W,KF_H)) return true;
    kf_paint_free(v);
    return false;
}

void kw_logo(kf_paint *v,int x,int y,int width)
{
    kf_stamp(v,kilix_asset_atlas_cell(v->art+KF_LOGO,0,0),
             x,y,width,width/2,1,255,0,0);
}

void kw_fit(kf_paint *v,int align,int x,int y,int height,int max_width,
            unsigned color,const char *label)
{
    int size=height;
    while (size>9 && kf_width(size,label)>max_width) --size;
    kf_head(v,align,x,y+(height-size)/2,size,color,label);
}

void kw_star(kf_paint *v,int x,int y,int radius,unsigned color,int alpha)
{
    static const int shape[10][2]={{0,-100},{24,-31},{95,-31},{38,12},{59,81},
                                   {0,40},{-59,81},{-38,12},{-95,-31},{-24,-31}};
    float xs[10],ys[10];
    for (int i=0;i<10;++i) {
        xs[i]=(float)x+(float)(radius*shape[i][0])*.01f;
        ys[i]=(float)y+(float)(radius*shape[i][1])*.01f;
    }
    sr_fill_polygon_aa(&v->canvas,xs,ys,10,color,(float)alpha/255.f);
}

void kw_sheen(kf_paint *v,int x,int y,int w,int h,unsigned color)
{
    kf_slab(v,x-3,y-3,w+6,h+8,h/3,INK,255);
    kf_slab(v,x,y,w,h,h/3,sr_scale_rgb(color,.74f),255);
    kf_slab(v,x+1,y,w-2,h-3,h/3,color,255);
    kf_slab(v,x+h/6,y,w,h/2,h/6,PEARL,53);
    kf_box(v,x+h/3,y,w-1,1,PEARL,153);
    kf_slab(v,x+w+5,y,5,h,h/3,color,255);
    kf_slab(v,x+w+14,y,3,h,h/3,color,174);
}

void kw_confetti(kf_paint *v,unsigned time)
{
    uint32_t seed=64371u;
    const unsigned colors[]={P1,P2,SUN,0xf969d9,MINT,PEARL};
    for (int j=0;j<102;++j) {
        unsigned r=kf_random(&seed);
        int y=(int)((r+time*(3+r%5))%826u)-200;
        if (y<-12 || y>KF_H) continue;
        int x=(int)((r/41+time*(1+r%3))%995u)-14;
        kf_slab(v,x,y,3+(int)(r%4),5+(int)(r%6),(int)((r+time/5)%11)-5,
                colors[r%6],199);
    }
}

const char *kw_side(const kw_game *g,int side)
{
    if (g->screen==DEMO) return side?"CPU 2":"CPU 1";
    if (!side) return "P1";
    return g->mode==LOCAL?"P2":g->mode==PRACTICE?"Gym":"CPU";
}

static void meter(kf_paint *v,int x,int y,int w,int h,int side,int value,
                  int trail,unsigned color)
{
    int n=kf_clamp(w*value/1000,0,w),t=kf_clamp(w*trail/1000,0,w);
    kf_slab(v,x-2,y-2,w+4,h+4,4,INK,255);
    kf_slab(v,x,y,w,h,4,0x263258,255);
    if (t>n) kf_slab(v,side?x+w-t:x,y,t,h,4,0xffebde,197);
    int start=side?x+w-n:x;
    if (n) {
        kf_slab(v,start,y,n,h,4,sr_scale_rgb(color,.75f),255);
        kf_slab(v,start+1,y,n,h-2,3,color,255);
        kf_slab(v,start+2,y,n,h/3,2,IVORY,94);
        kf_box(v,side?start+2:start+n-2,y,3,h,PEARL,181);
    }
    for (int j=1;j<10;++j) kf_slab(v,x+j*w/10,y,2,h,4,INK,103);
}

static void corners(kf_paint *v,const kw_game *g,int i)
{
    const kw_match *m=&g->match;
    const kw_fighter *p=&m->p[i];
    const kf_profile *cast=&kf_cast[p->id];
    int x=i?549:80,y=7;
    unsigned color=team_colors[i];
    kf_slab(v,i?552:-50,y,449,62,i?-13:13,INK,249);
    kf_slab(v,i?556:-49,y+2,443,57,i?-12:12,NAVY,255);
    kf_slab(v,i?886:-28,y,112,63,i?-10:10,color,255);
    kf_slab(v,i?889:-32,y+2,110,58,i?-10:10,INK,160);
    sr_canvas_set_clip(&v->canvas,i?889:0,y,71,62);
    kf_avatar(v,p->id,i?888:0,y-2,69,i?-1:1);
    sr_canvas_reset_clip(&v->canvas);
    kf_head(v,i?ALIGN_RIGHT:ALIGN_LEFT,i?873:94,y+5,16,color,kw_side(g,i));
    kw_fit(v,i?ALIGN_RIGHT:ALIGN_LEFT,i?806:154,y+4,17,209,PEARL,cast->name);
    if (m->rule!=STANDARD) {
        char score[12];
        kf_number(score,sizeof score,m->scores[i]);
        kf_type(v,CENTER,i?568:394,y+4,17,SUN,score);
    }
    meter(v,x+4,y+26,323,14,i,1000*p->hp/cast->life,
          1000*p->trail/cast->life,p->hp<cast->life/4?0xff374e:color);
    bool full=p->pop==MAX_POP;
    unsigned fill=full?SUN:0xe49232;
    meter(v,x+(i?46:3),y+47,278,8,i,p->pop*10,p->pop*10,fill);
    kf_type(v,i?ALIGN_LEFT:ALIGN_RIGHT,i?558:404,y+45,11,
            full?SUN:MUTED,full?"MAX":"HYPE");
}

static void clock_face(kf_paint *v,const kw_game *g)
{
    const kw_match *m=&g->match;
    int s=(m->remaining+KF_HZ-1)/KF_HZ;
    char timer[24],label[40];
    if (m->practice) strcpy(timer,"GYM");
    else (void)snprintf(timer,sizeof timer,"%d:%02d",s/60,s%60);
    if (g->screen==DEMO) strcpy(label,"DEMO");
    else if (m->practice) (void)snprintf(label,sizeof label,"%s",dummies[g->dummy]);
    else if (g->mode==TOUR) (void)snprintf(label,sizeof label,"TOUR %d/5",g->run.leg+1);
    else if (m->rule==BEST_OF_THREE) (void)snprintf(label,sizeof label,"FALL %d",m->fall);
    else (void)snprintf(label,sizeof label,"%s",m->rule==IRON?"IRON":"1 FALL");
    for (int row=0;row<70;++row) {
        int half=68-row/5;
        kf_box(v,480-half,5+row,2*half,1,INK,255);
        kf_box(v,483-half,5+row,2*half-6,1,row<3 || row>66?SUN:GOLD,255);
        if (row>3 && row<=66)
            kf_box(v,486-half,5+row,2*half-12,1,row<36?0x151f45:0x0a0f2b,255);
    }
    kw_fit(v,CENTER,480,14,31,103,s<=10 && !m->practice?P1:PEARL,timer);
    kw_fit(v,CENTER,480,52,13,90,SUN,label);
}

static const char *hints(const kw_game *g,int i,char *text,size_t n)
{
    const kw_match *m=&g->match;
    const kw_fighter *p=&m->p[i],*q=&m->p[1-i];
    if (p->message_time) return p->message;
    if (g->screen==DEMO || !g->save.setting[HINTS] || (i && g->mode!=LOCAL)) {
        if (p->state==ATTACK && p->move!=SPECIAL) return move_names[p->move];
        return wrestlers[p->id].finisher;
    }
    const kf_labels *k=kf_controls(g->layout[i],i);
    kd_point grab=kw_range(p,GRAB);
    grab.x+=21*U;
    if (kw_can_cover(p,q)) {
        if (kw_on_ropes(q)) snprintf(text,n,"%s + %s   Pull into pin",k->down,k->foot);
        else if (q->grounded) snprintf(text,n,"%s   Pin       %s   Submission",k->foot,k->art);
        else snprintf(text,n,"%s  Pin    %s  Lock    %s  Elbow",k->foot,k->art,k->hand);
    } else if (p->state==DOWNED) return "Watch for the pin";
    else if (p->state==WHIPPED) return "Irish whip";
    else if (kw_can_finish(p,q)) snprintf(text,n,"%s   Finisher",k->art);
    else if (p->state==SPRINT) snprintf(text,n,"%s   Clothesline",k->hand);
    else if (kw_corner(p)) snprintf(text,n,"%s   Top rope splash",k->art);
    else if (q->state==WHIPPED) snprintf(text,n,"%s   Catch the rebound",k->hand);
    else if (kw_ready(p) && kw_reach(p,q,151,MAT_Y*2) &&
             (q->pos.y-p->pos.y>grab.y || p->pos.y-q->pos.y>grab.y))
        snprintf(text,n,"%s   Line up with rival",q->pos.y<p->pos.y?k->up:k->down);
    else if (kd_in_range(p->pos,q->pos,grab))
        snprintf(text,n,"%s   Grapple       %s   Guard",k->foot,k->guard);
    else snprintf(text,n,"%s  Strike    %s  Grab    %s  Dropkick",k->hand,k->foot,k->art);
    return text;
}

static void lesson_hint(const kw_game *g,char *text,size_t n)
{
    const kf_labels *k=kf_controls(g->layout[0],0);
    if (g->dummy!=COACH && g->drill>=KICK_OUT_DRILL && g->drill<DRILLS) {
        snprintf(text,n,"%s   Defense drills",g->layout[0]==KF_PAD?"LB to Coach":"Enter");
        return;
    }
    switch (g->drill) {
    case 0: snprintf(text,n,"Move up or down"); break;
    case 1: snprintf(text,n,"%s twice to slam",k->foot); break;
    case 2: snprintf(text,n,"%s then %s to whip",k->foot,k->art); break;
    case 3: snprintf(text,n,"%s up close for finisher",k->art); break;
    case 4: snprintf(text,n,"%s over rival to pin",k->foot); break;
    case 5: snprintf(text,n,"%s in a corner to dive",k->art); break;
    case 6: snprintf(text,n,"%s over rival for a tap out",k->art); break;
    case KICK_OUT_DRILL: snprintf(text,n,"Tap %s in green to kick out",k->hand); break;
    case REVERSAL_DRILL: snprintf(text,n,"Tap %s in green to reverse",k->guard); break;
    case GUARD_DRILL: snprintf(text,n,"Hold %s to block",k->guard); break;
    default: snprintf(text,n,"All drills complete"); break;
    }
}

static void hint_bar(kf_paint *v,const kw_game *g)
{
    for (int i=0;i<2;++i) {
        int x=i?556:7;
        kf_slab(v,x,493,391,38,12,INK,220);
        kf_slab(v,i?933:14,495,6,34,9,team_colors[i],255);
        char text[88];
        const char *hint=hints(g,i,text,sizeof text);
        if (g->screen==DEMO)
            hint=i?"Esc   Main menu":venues[g->match.stage];
        else if (g->mode==PRACTICE && (g->dummy==COACH || i)) {
            if (i) { lesson_hint(g,text,sizeof text); hint=text; }
            else hint=g->coach_wait?(g->coach_pass?"Good defense":"Try again"):"Watch the coach";
        }
        kw_fit(v,CENTER,x+201,504,16,352,i?SKY:PEARL,hint);
    }
    if (g->match.practice) {
        const kf_labels *k=kf_controls(g->layout[0],0);
        bool pad=g->layout[0]==KF_PAD;
        kf_slab(v,243,77,466,25,7,INK,219);
        const char *title=g->dummy==COACH?
            (pad?"LB  Free practice       RB  Retry":"Enter  Free practice       T  Retry"):
            (pad?"LB  Partner / Coach    Select  Range    RB  Reset":
                 "M  Partner    Enter  Defense    V  Range    T  Reset");
        kw_fit(v,CENTER,480,83,13,452,PEARL,title);
        if (g->boxes) {
            /* These are effective inputs after both layouts are combined. */
            unsigned bits=g->last[0].held|g->last[0].tap;
            const char *const name[]={k->left,k->right,k->up,k->down,k->hand,k->foot,k->art,k->guard};
            for (unsigned i=0;i<8;++i) {
                int x=276+(int)i*51;
                bool on=(bits&(1u<<i))!=0;
                kf_slab(v,x,106,46,23,5,on?SUN:INK,on?255:214);
                kw_fit(v,CENTER,x+25,111,13,41,on?INK:PEARL,name[i]);
            }
        }
    }
}

static void callout(kf_paint *v,int y,const char *label,unsigned accent,int height)
{
    int w=kf_clamp(kf_width(height,label)+68,180,817),x=480-w/2;
    kf_slab(v,x-9,y-11,w,height+24,18,INK,227);
    for (int j=0;j<3;++j) {
        kf_slab(v,x-22-10*j,y-8,6,height+17,15,accent,255-57*j);
        kf_slab(v,x+w-1+10*j,y-8,6,height+17,15,accent,255-57*j);
    }
    kf_box(v,x+13,y-10,w-5,2,accent,242);
    kf_box(v,x-7,y+height+10,w-5,2,accent,242);
    kw_fit(v,CENTER,480,y,height,w-40,PEARL,label);
}

static void pin_meter(kf_paint *v,const kw_game *g)
{
    const kw_link *l=&g->match.pair;
    int defender=1-l->owner;
    if (l->duration<COUNT_TICKS) {
        callout(v,103,"Rope break",GOLD,24);
        return;
    }
    int t=l->age%COUNT_TICKS,slot=10,left=237,top=500;
    kf_slab(v,14,488,917,49,13,INK,251);
    bool prompt=(defender==0 || g->mode==LOCAL) && g->screen!=DEMO;
    const kf_labels *k=kf_controls(g->layout[defender],defender);
    char cue[32];
    snprintf(cue,sizeof cue,"%s   Kick out",k->hand);
    const char *text=prompt?cue:"Pin attempt";
    if (l->attempt) text="Missed";
    kw_fit(v,CENTER,132,503,19,198,l->attempt?P1:team_colors[defender],text);
    kf_box(v,left-3,top-3,COUNT_TICKS*slot+6,29,PEARL,199);
    kf_box(v,left,top,COUNT_TICKS*slot,23,0x273b60,255);
    kf_box(v,left+slot*(l->target-l->window),top,
           slot*(2*l->window+1),23,l->attempt?0x607882:MINT,255);
    for (int i=0;i<COUNT_TICKS;++i)
        kf_box(v,left+slot*i,top,1,i%4?5:11,INK,134);
    kf_box(v,left+slot*t-1,top-9,12,42,INK,255);
    kf_box(v,left+slot*t+2,top-6,6,36,PEARL,255);
    for (int j=0;j<3;++j) {
        int x=762+59*j;
        char number[4];
        kf_number(number,sizeof number,j+1);
        kf_disc(v,x,512,20,j<l->count?SUN:j==l->count?PEARL:0x47546c,255);
        kf_disc(v,x,512,17,j<l->count?GOLD:NAVY,255);
        kf_type(v,CENTER,x,501,22,j<l->count?INK:PEARL,number);
    }
    if (l->count && t<25)
        callout(v,103,l->count==1?"ONE":"TWO",SUN,36);
}

static void submission_meter(kf_paint *v,const kw_game *g)
{
    const kw_link *l=&g->match.pair;
    if (l->duration<COUNT_TICKS) {
        callout(v,103,"Rope break",GOLD,24);
        return;
    }
    int dx=(l->arrow==RIGHT)-(l->arrow==LEFT),dy=(l->arrow==DOWN)-(l->arrow==UP);
    const char *direction=dx<0?"Left":dx>0?"Right":dy<0?"Up":"Down";
    kf_slab(v,348,85,252,49,13,INK,251);
    int x=398,y=107;
    kf_line(v,x-14*dx,y-14*dy,x+12*dx,y+12*dy,6,SUN,255);
    for (int s=-1;s<=1;s+=2)
        kf_line(v,x+15*dx,y+15*dy,x+2*dx+12*s*dy,y+2*dy+12*s*dx,6,SUN,255);
    kf_head(v,CENTER,505,95,24,PEARL,direction);
    kf_box(v,354,130,246-246*(l->age%COUNT_TICKS)/COUNT_TICKS,4,GOLD,255);

    kf_slab(v,14,487,917,50,13,INK,251);
    int line=280+4*(l->owner?100-l->pressure:l->pressure);
    kf_box(v,278,511,404,17,PEARL,255);
    kf_box(v,280,513,line-280,13,P1,255);
    kf_box(v,line,513,680-line,13,P2,255);
    kf_box(v,line-5,507,10,25,INK,255);
    kf_box(v,line-3,509,6,21,PEARL,255);
    char text[48];
    (void)snprintf(text,sizeof text,"Submission    %d / %d",l->count+1,LOCK_BEATS);
    kf_type(v,CENTER,480,491,14,SUN,text);
    for (int i=0;i<2;++i) {
        bool human=g->screen!=DEMO && (!i || g->mode==LOCAL);
        bool tried=(l->answered&(1u<<i))!=0,hit=(l->correct&(1u<<i))!=0;
        int at=i?813:147;
        const char *action=i==l->owner?"Tighten":"Escape";
        (void)snprintf(text,sizeof text,"%s     %s",kw_side(g,i),action);
        kw_fit(v,CENTER,at,493,14,218,team_colors[i],text);
        const kf_labels *k=kf_controls(g->layout[i],i);
        const char *key=dx<0?k->left:dx>0?k->right:dy<0?k->up:k->down;
        const char *answer=tried?(hit?"Good":"Missed"):human?key:"...";
        kw_fit(v,CENTER,at,511,19,215,tried?(hit?MINT:P1):PEARL,answer);
    }
}

static void pair_hints(kf_paint *v,const kw_game *g)
{
    const kw_match *m=&g->match;
    const kw_link *l=&m->pair;
    int i=l->owner;
    if (l->kind==COVER) { pin_meter(v,g); return; }
    if (l->kind==SUBMISSION) { submission_meter(v,g); return; }
    kf_slab(v,15,489,914,49,14,INK,247);
    if (l->kind==CLINCH) {
        const kf_labels *k=kf_controls(g->layout[i],i);
        char cue[128];
        snprintf(cue,sizeof cue,"P%d    %s  Slam    %s %s  Suplex    %s %s  Bomb    %s  Whip    %s  Knee",
                 i+1,k->foot,k->up,k->foot,k->down,k->foot,k->art,k->hand);
        const char *label=cue;
        if ((i && g->mode!=LOCAL) || g->screen==DEMO)
            label=g->screen==DEMO?"Lock up":"Watch for the reversal";
        kw_fit(v,CENTER,480,502,18,852,team_colors[i],label);
        kf_box(v,40,530,880*(l->duration-l->age)/l->duration,3,team_colors[i],255);
    } else if (l->kind==WINDUP) {
        int window=kw_reversal_width(l->move);
        bool can=kw_can_reverse(l);
        bool prompt=(i || g->mode==LOCAL) && g->screen!=DEMO;
        const kf_labels *k=kf_controls(g->layout[1-i],1-i);
        char cue[32];
        snprintf(cue,sizeof cue,"%s   %s",k->guard,can?"Reverse":"in green");
        const char *label=!prompt?kw_side(g,i):l->attempt?"Too soon":cue;
        kw_fit(v,CENTER,205,503,18,342,m->banner_color,m->banner);
        kf_box(v,396,505,265,13,0x425376,255);
        int span=265*window/l->duration;
        kf_box(v,661-span,505,span,13,MINT,255);
        kf_box(v,394+265*l->age/l->duration,500,4,23,PEARL,255);
        kw_fit(v,CENTER,797,502,19,212,can?MINT:PEARL,label);
    } else {
        kw_fit(v,CENTER,480,498,27,840,l->kind==TOSS?SUN:PEARL,
               l->kind==TOSS?m->banner:"Pull in");
    }
}

static void hud(kf_paint *v,const kw_game *g)
{
    const kw_match *m=&g->match;
    corners(v,g,0);
    corners(v,g,1);
    clock_face(v,g);
    if (m->phase==INTRO) {
        const char *label=m->practice?"Practice":venues[m->stage];
        callout(v,375,label,stage_colors[m->stage],35);
        hint_bar(v,g);
    } else if (m->phase==VERDICT || m->phase==COMPLETE) {
        const char *label=m->reason==PINFALL?"Three!":m->reason==TAP_OUT?"Tap out!":
                          m->winner<0?"Draw":"Decision";
        char victory[80];
        if (m->winner>=0 && m->phase_tick>42) {
            const char *name=kf_cast[m->p[m->winner].id].name;
            (void)snprintf(victory,sizeof victory,"%s wins%s",name,m->next_fall?" the fall":"");
            label=victory;
        }
        callout(v,398,label,m->winner<0?SUN:team_colors[m->winner],35);
    } else if (m->pair.kind!=SEPARATE) pair_hints(v,g);
    else {
        hint_bar(v,g);
        if (m->banner_time>0) {
            if (m->phase_tick<40) callout(v,216,m->banner,GOLD,42);
            else callout(v,m->practice?(g->boxes?151:127):93,m->banner,m->banner_color,18);
        }
    }
}

void kw_draw(kf_paint *v,const kw_game *g)
{
    v->tick=g->tick;
    v->motion=g->save.setting[MOTION]!=0;
    v->dx=v->dy=0;
    sr_canvas_reset_clip(&v->canvas);
    if (g->screen==RING || g->screen==DEMO || g->screen==PAUSED) {
        kw_ring(v,g);
        hud(v,g);
    }
    if (g->screen!=RING && g->screen!=DEMO) kw_menus(v,g);
    if (g->save_error && g->screen==TITLE)
        kf_head(v,ALIGN_RIGHT,930,15,14,SUN,"Save unavailable");
}
