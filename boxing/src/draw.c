#include "draw.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

bool kb_paint_init(kf_paint *v,const char *root)
{
    static const kc_theme theme={"kilix-boxing",
        {"switchyard","pier","sunspire","orbit","title","logo","kit"},576,"motion-"};
    return kc_paint_init(v,root,&theme,NULL);
}

void kb_sprite(kf_paint *v,int id,kb_action frame,int side,int x,int y,int h,int flash)
{
    v->blue_ink=side!=0;
    kf_sprite(v,id+(frame>=BOUNCE?KC_ALT:0),(kf_pose)(frame%16),
              side?-1:1,x,y,h,255,0xffecbe,flash);
    v->blue_ink=false;
}

void kb_face(kf_paint *v,int id,int side,int x,int y,int size)
{
    v->blue_ink=side!=0;
    kf_avatar(v,id,x,y,size,side?-1:1);
    v->blue_ink=false;
}

void kb_object(kf_paint *v,int id,int x,int base,int height)
{
    kilix_asset_region s=kilix_asset_atlas_cell(v->art+KC_EXTRA,(unsigned)id%2,(unsigned)id/2);
    int w=304*height/240;
    kf_stamp(v,s,x-w/2,base-height+height/40,w,height,1,255,0,0);
}

void kb_shadow(kf_paint *v,int x,int y,int radius)
{
    for (int i=0;i<4;i++)
        sr_fill_ellipse(&v->canvas,(float)x,(float)y,(float)(radius-i*9),
                        (float)(17-i*3),0x00071a,.25f);
}

void kb_star(kf_paint *v,int x,int y,int r,unsigned color)
{
    for (int i=0;i<5;i++) {
        double a=1.25663706*i;
        float xx[4]={(float)x,(float)x+(float)(r*.43*sin(a-.6283)),
                     (float)x+(float)(r*sin(a)),(float)x+(float)(r*.43*sin(a+.6283))};
        float yy[4]={(float)y,(float)y-(float)(r*.43*cos(a-.6283)),
                     (float)y-(float)(r*cos(a)),(float)y-(float)(r*.43*cos(a+.6283))};
        sr_fill_convex(&v->canvas,xx,yy,4,color,1.f);
    }
}

void kb_label(kf_paint *v,int align,int x,int y,int height,int width,unsigned color,const char *s)
{
    int h=kc_fit(height,width,s);
    kf_head(v,align,x,y+(height-h)/2,h,color,s);
}

void kb_footer(kf_paint *v,const char *left,const char *right)
{
    kf_box(v,0,505,KF_W,35,DEEP,244);
    kf_box(v,0,505,KF_W,2,DIM,100);
    kf_slab(v,19,515,6,15,5,BRASS,255);
    kb_label(v,ALIGN_LEFT,35,515,15,551,PAPER,left);
    kb_label(v,ALIGN_RIGHT,938,515,15,345,BRASS,right);
}

void kb_bar(kf_paint *v,int x,int y,int w,int h,int value,int limit,unsigned color,bool reverse)
{
    int fill=kf_clamp(value,0,limit)*w/limit;
    int at=x+(reverse?w-fill:0);
    kf_box(v,x-2,y-2,w+4,h+4,DEEP,255);
    kf_box(v,x,y,w,h,0x384461,255);
    kf_box(v,at,y,fill,h,color,255);
    kf_box(v,at,y,fill,2,0xffffff,118);
    kf_box(v,at,y+h-2,fill,2,DEEP,80);
    for (int i=1;i<10;i++) kf_box(v,x+w*i/10,y,2,h,DEEP,105);
    if (fill>2) kf_box(v,at+(reverse?0:fill-2),y,2,h,IVORY,207);
}

void kb_lane(kf_paint *v,int x,int y,int w,int cursor,int span,int early,int late,bool pressed)
{
    int left=early*w/(2*span),right=late*w/(2*span);
    int p=x+w/2+cursor*w/(2*span);
    kf_box(v,x-4,y-4,w+8,29,DEEP,255);
    kf_box(v,x,y,w,21,0x3a4561,255);
    kf_box(v,x+w/2-left,y,left+right+1,21,0x148a72,255);
    kf_box(v,x+w/2-left/3,y,left/3+right/3+1,21,MINT,255);
    if (!late) kf_box(v,x+w/2-1,y-4,3,29,PAPER,255);
    for (int i=0;i<=20;i++)
        kf_box(v,x+w*i/20-1,y,2,i%5?4:8,PAPER,144);
    kf_box(v,p-5,y-5,11,31,DEEP,255);
    kf_box(v,p-3,y-4,7,29,pressed?DIM:BRASS,255);
    kf_box(v,p-2,y-3,2,27,PAPER,202);
}

void kb_particles(kf_paint *v,int x,int y,int age,int force,int dir,unsigned color)
{
    if (age<0 || age>=13) return;
    if (!v->motion) { kf_disc(v,x,y,9,color,160-age*10); return; }
    uint32_t seed=(uint32_t)(x+7*y+force);
    int alpha=255-age*17;
    int radius=(14+force*6)*(14-age)/14;
    kf_glow(v,x,y,radius*2,color,alpha/2);
    for (int n=0;n<17;n++) {
        double angle=(double)(kf_random(&seed)%628u)*.01;
        int dx=(int)(sin(angle)*105)+15*dir,dy=(int)(cos(angle)*89)-18;
        int start=age*(force+2);
        int len=(int)(kf_random(&seed)%41)+12+force*3;
        kf_line(v,x+start*dx/100,y+start*dy/100,x+(start+len)*dx/100,
                y+(start+len)*dy/100,n%3+1,n%2?IVORY:color,alpha);
    }
    if (age<=6) {
        kb_star(v,x,y,radius+5,color);
        kf_disc(v,x,y,radius/2,IVORY,alpha);
    }
}

static void backdrop(kf_paint *v,const kb_game *g)
{
    const kb_match *m=kb_view(g);
    int pan=(KF_W-m->p[0].x-m->p[1].x)/33;
    int shake=v->motion?m->shake:0;
    unsigned tick=(unsigned)m->age;
    v->dx=shake*(tick%2?1:-1)/2;
    v->dy=shake*(tick%3?1:-1)/3;
    kf_scene(v,g->venue,v->dx+pan,v->dy);
    if (g->venue && v->motion) {
        for (unsigned i=0;i<3;i++) {
            uint32_t seed=(tick+25*i)/47u+113u*i+81;
            int x=51+(int)(kf_random(&seed)%851u);
            int y=278+(int)(kf_random(&seed)%61u);
            int glow=8-(int)((tick+25*i)%47);
            if (glow>0) {
                kf_glow(v,x+pan,y,16,PAPER,glow*9);
                kf_line(v,x+pan-8,y,x+pan+8,y,1,IVORY,glow*23);
                kf_disc(v,x+pan,y,2,IVORY,glow*26);
            }
        }
    }
}

/* Point of contact on the leading glove. The cast has different proportions
 * and hand heights. Sample the ink before any team swap or impact tint.
 * Ignore isolated outline pixels, tails and the lower part of the trunks. */
kb_point kb_glove(const kf_paint *v,int id,kb_action pose,int h)
{
    int sheet=id+(pose>=BOUNCE?KC_ALT:0);
    kilix_asset_region s=kilix_asset_atlas_cell(v->art+sheet,(unsigned)pose%4,(unsigned)pose%16/4);
    int tip=0,sum=0,n=0;
    for (int x=302;x>=152 && (!tip || x>tip-10);x--) {
        int total=0,hits=0;
        for (int y=5;y<184;y++) {
            const uint8_t *p=s.pixels+(size_t)y*s.stride+4*x;
            if (p[3]<176 || p[0]<104 || p[0]-p[1]<65 ||
                p[0]-p[2]<60 || abs(p[1]-p[2])>29) continue;
            hits++;
            total+=y;
        }
        if (hits<4) continue;
        if (!tip) tip=x;
        n+=hits;
        sum+=total;
    }
    if (!n) return (kb_point){h/2,-h/2};
    return (kb_point){(tip-152)*h/208,(sum/n-234)*h/208};
}

/* Place the planted foot from the actual glove tip. Show the step in
 * during startup, keep it planted for contact, then step back on recovery.
 * Clamping to the simulated reach prevents stretching a missed punch. */
static int punch_height(int h,int other,kb_action pose)
{
    if (pose==HIGH_CROSS || pose==LIFT)
        return kf_clamp(other*9/10,h*89/100,h);
    return h;
}

static int reach_offset(kb_point hand,int distance,kb_action pose)
{
    int near=pose==HIGH_CROSS?26:pose==LIFT?42:pose==DIG?38:37;
    return kf_clamp(distance-near-hand.x,-24,150);
}

static void player(kf_paint *v,const kb_game *g,int side)
{
    const kb_match *m=kb_view(g);
    const kb_boxer *p=m->p+side;
    int dir=side?-1:1;
    int x=p->x+v->dx,feet=423+v->dy;
    kb_action pose=kb_pose(p,v->motion?m->age:0);
    int height=kb_height(p->id);
    if (m->phase==FINISHED) pose=m->winner==side?CHEER:SPENT;
    if (m->phase==COUNTING || (m->phase==FINISHED && m->verdict!=DECISION)) {
        int elapsed=m->verdict==KNOCKOUT?80:m->phase_time;
        int travel=kf_clamp(elapsed-5,0,30);
        if (p->hp<=0) {
            int to=side?686:274;
            x+=(to-x)*travel/30;
            if (m->phase==COUNTING && p->rise) pose=KNEEL;
            else if (elapsed<9) pose=p->body_hurt?FOLDED:ROCKED;
            else if (elapsed<17) pose=SITTING;
            else pose=DOWNED;
        } else {
            int to=side?739:221;
            x+=(to-x)*travel/30;
            if (elapsed<=5) pose=kb_pose(p,m->age);
            else if (m->phase==COUNTING)
                pose=travel<30 && travel%16<8?SHUFFLE:STANCE;
        }
    }
    /* The contact cel precedes the recoil. During the brief freeze keep
     * the struck boxer at the contact point, before the push is applied. */
    const kb_fx *hit=&m->fx[side];
    if (hit->time>8 && p->hit_flash && (pose==ROCKED || pose==FOLDED)) {
        x=hit->x-dir*hit->distance+v->dx;
        if (pose==ROCKED) pose=STANCE;
    }
    if (p->move && (m->phase==LIVE || (m->phase_time<=5 &&
         (m->phase==COUNTING || m->verdict==STOPPAGE)))) {
        kd_timing t=kb_shots[p->move].time;
        int start=p->elapsed-(int)t.startup;
        int end=(int)t.active+5-start;
        int weight=kf_clamp(start+6,0,6)*kf_clamp(end+5,0,6);
        if (weight) {
            const kb_boxer *other=m->p+1-side;
            const kb_fx *fx=m->fx+1-side;
            bool landed=fx->time && fx->move==p->move && start>=0;
            int range=kb_reach(p,p->move);
            int gap=landed?fx->distance:kf_clamp(abs(p->x-other->x),0,range);
            kb_action punch=kb_shots[kb_kind(p)].pose;
            int full=punch_height(height,kb_height(other->id),punch);
            kb_point hand=kb_glove(v,p->id,punch,full);
            if (pose==punch) height=full;
            if (landed) x=fx->x+v->dx;
            x+=dir*reach_offset(hand,gap,punch)*weight/36;
        }
    }
    if (pose==DOWNED) {
        x=kf_clamp(x-dir*35,184,776);
        kb_shadow(v,x,feet,154);
    } else {
        kb_shadow(v,x,feet,101);
    }
    if (v->motion) {
        if (pose==STANCE || pose==COVER || pose==SHELL)
            feet-=(int)(2.6+2.6*sin(.19*m->age+side*2));
        if (pose==SHUFFLE || pose==BOUNCE) feet-=4;
        if (pose==ROCKED) x-=dir*(p->hit_flash+1);
    }
    if (m->phase==LIVE && p->move==SPECIAL) {
        int size=79+2*kf_clamp(p->elapsed,0,20);
        kf_glow(v,x,feet-height/2,size,BRASS,69);
        if (v->motion) for (int n=0;n<9;n++) {
            int y=feet-47-(p->elapsed*2+34*n)%188;
            int pos=x-dir*(54+(n*13)%62);
            kf_line(v,pos,y,pos-dir*(17+n*4),y+4,2,n%2?PAPER:BRASS,176);
        }
    }
    kb_sprite(v,p->id,pose,side,x,feet,height,
              v->motion && m->phase==LIVE?p->hit_flash*12:0);
    if (m->phase!=LIVE) return;
    kb_move move=p->brain.tell?p->brain.plan:p->move;
    int startup=kb_shots[move].time.startup;
    int left=p->brain.tell?p->brain.tell+startup:startup-p->elapsed;
    bool opponent=side || g->mode==LOCAL || g->mode==ATTRACT;
    if (opponent && g->save.setting[ASSIST] && !p->stun && move && move!=STRAIGHT && left>0) {
        kb_move kind=move==SPECIAL?kb_roster[p->id].finisher:move;
        int y=kf_clamp(feet-height-33,m->spar && g->lesson==SCHOOL?129:119,176);
        unsigned color=kind==BODY?MINT:BRASS;
        kf_slab(v,x-49,y,92,26,6,DEEP,230);
        kf_type(v,CENTER,x,y+4,15,color,kind==BODY?"Body":kind==UPPER?"Upper":"High");
        kf_box(v,x-41,y+22,kf_clamp(left*82/startup,1,82),3,color,255);
    }
}

static void boxer_hud(kf_paint *v,const kb_game *g,int i)
{
    const kb_match *m=kb_view(g);
    const kb_boxer *p=m->p+i;
    unsigned color=i?BLUE:RED;
    int x=i?KF_W-85:11,base=i?538:92;
    int align=i?ALIGN_RIGHT:ALIGN_LEFT;
    int name=i?866:94;
    int edge=i?535:-4;
    kf_slab(v,edge,7,425,72,i?-16:16,DEEP,236);
    kf_slab(v,edge,76,425,3,i?-1:1,color,254);
    kf_box(v,x,10,72,64,color,170);
    kf_box(v,x+2,12,68,60,NAVY,219);
    sr_canvas_set_clip(&v->canvas,x,10,72,64);
    kb_face(v,p->id,i,x,11,72);
    sr_canvas_reset_clip(&v->canvas);
    kb_label(v,align,name,12,20,242,PAPER,kf_cast[p->id].name);
    for (int j=0;j<3;j++) {
        int cx=(i?558:402)+(i?21:-21)*j;
        kf_disc(v,cx,23,7,0x485777,255);
        if (j<m->cards[m->round].stats[1-i].drops)
            kb_star(v,cx,23,8,BRASS);
    }
    kb_bar(v,base,37,330,18,p->hp,p->max_hp,
           v->motion && p->hp*4<p->max_hp && m->age%22<11?0xff7447:color,i!=0);
    kb_bar(v,base,61,330,8,p->gas,KB_GAS,p->winded?RED:MINT,i!=0);
    int ox=i?624:0;
    kf_slab(v,ox,472,336,68,i?14:-14,DEEP,236);
    kf_slab(v,ox,472,336,3,i?1:-1,color,252);
    bool full=p->power==KB_POWER;
    kb_label(v,align,i?941:19,483,19,238,full?BRASS:PAPER,kb_roster[p->id].call);
    if (full) {
        const kf_labels *k=kf_controls(g->layout[i],i);
        char command[24];
        snprintf(command,sizeof command,"%s + %s",k->guard,k->art);
        kf_type(v,i?ALIGN_LEFT:ALIGN_RIGHT,i?656:305,485,15,BRASS,
                (i && g->mode!=LOCAL) || g->mode==ATTRACT?"Ready":command);
    }
    else kf_type(v,i?ALIGN_LEFT:ALIGN_RIGHT,i?656:305,486,13,DIM,"Power");
    kb_bar(v,i?649:19,510,292,14,p->power,KB_POWER,full?BRASS:0xff9c3d,i!=0);
    if (p->notice_time && m->phase==LIVE) {
        int cx=i?849:111;
        char label[64];
        if (p->notice==COMBINATION)
            snprintf(label,sizeof label,"%d hit combo",p->combo?p->combo:p->peak);
        else snprintf(label,sizeof label,"%s",kb_notice(p));
        int w=kf_width(18,label)+31;
        kf_slab(v,cx-w/2-4,89,w,28,8,DEEP,218);
        kb_label(v,CENTER,cx,94,18,w,p->notice==STRUCK?PAPER:BRASS,label);
    }
}

static void school_hud(kf_paint *v,const kb_game *g)
{
    const kb_school *s=&g->school;
    int n=s->index;
    const kf_labels *k=kf_controls(g->layout[0],0);
    char prompt[112];
    if (n==KB_CLASSES) {
        kf_box(v,0,86,960,377,DEEP,164);
        kf_slab(v,161,160,610,213,27,DEEP,239);
        kb_label(v,CENTER,480,194,40,552,BRASS,"School complete");
        for (int i=0;i<KB_CLASSES;i++) kb_star(v,312+48*i,273,19,BRASS);
        kb_label(v,CENTER,480,320,18,550,PAPER,"Try a timed drill or take on a sparring partner.");
        snprintf(prompt,sizeof prompt,"%s   Training gym",k->ok);
        kb_label(v,CENTER,480,482,17,263,BRASS,prompt);
        snprintf(prompt,sizeof prompt,"%s   Repeat lessons",k->reset);
        kb_label(v,CENTER,480,510,14,270,PAPER,prompt);
        return;
    }
    bool signal=false;
    switch (n) {
    case 0:
        signal=kb_jab_in_range(g);
        if (signal) snprintf(prompt,sizeof prompt,"Now tap %s to jab",k->hand);
        else snprintf(prompt,sizeof prompt,"%sHold %s to move closer",
                      s->miss?"Too far!   ":"",k->right);
        break;
    case 1: snprintf(prompt,sizeof prompt,"Jab with %s. Tap %s as it lands for a one-two.",k->hand,k->foot); break;
    case 2: snprintf(prompt,sizeof prompt,"Beat a high guard. Hold %s and tap %s.",k->down,k->hand); break;
    case 3: snprintf(prompt,sizeof prompt,"Catch a duck. Hold %s and tap %s up close.",k->up,k->art); break;
    case 4: snprintf(prompt,sizeof prompt,"Hold %s to block the high punch.",k->guard); break;
    case 5: snprintf(prompt,sizeof prompt,"Hold %s and %s to block the body shot.",k->down,k->guard); break;
    case 6:
        if (s->slipped) { snprintf(prompt,sizeof prompt,"%s   Counter now!",k->hand); signal=true; }
        else if (kb_slip_cue(g)) { snprintf(prompt,sizeof prompt,"%s   Slip now!",k->up); signal=true; }
        else if (g->match.p[1].brain.tell) snprintf(prompt,sizeof prompt,"Get ready to slip");
        else snprintf(prompt,sizeof prompt,"Wait for the cue, then tap %s.",k->up);
        break;
    default: snprintf(prompt,sizeof prompt,"Full power! Hold %s and tap %s for your signature.",k->guard,k->art); break;
    }
    if (s->praise) snprintf(prompt,sizeof prompt,"%s",n==KB_CLASSES-1?"All eight lessons complete":"Good work!");
    kf_slab(v,212,89,526,38,10,DEEP,237);
    kb_label(v,CENTER,480,99,18,500,signal||s->praise?MINT:IVORY,prompt);
    kb_label(v,CENTER,480,481,17,270,BRASS,kb_class_names[n]);
    snprintf(prompt,sizeof prompt,"%s   Range    %s   Retry",k->boxes,k->reset);
    kb_label(v,CENTER,480,509,14,270,PAPER,prompt);
    for (int i=0;i<KB_CLASSES;i++)
        kb_star(v,385+i*27,460,9,i<n || (i==n && s->praise)?BRASS:i==n?IVORY:0x455475);
}

static void hud(kf_paint *v,const kb_game *g)
{
    const kb_match *m=kb_view(g);
    char s[72];
    for (int i=0;i<2;i++) boxer_hud(v,g,i);
    kf_box(v,422,2,116,82,BRASS,255);
    kf_box(v,425,5,110,76,DEEP,255);
    int sec=(m->remaining+59)/60;
    bool school=m->spar && g->lesson==SCHOOL;
    if (school) {
        snprintf(s,sizeof s,"%d / %d",kf_clamp(g->school.index+1,1,KB_CLASSES),KB_CLASSES);
        kb_label(v,CENTER,480,16,17,100,BRASS,"Lesson");
        kb_label(v,CENTER,480,43,24,102,PAPER,s);
    } else if (m->spar) {
        kf_type(v,CENTER,480,18,23,PAPER,"Free");
        kf_type(v,CENTER,480,50,18,BRASS,"Spar");
    } else {
        snprintf(s,sizeof s,"%d:%02d",sec/60,sec%60);
        kb_label(v,CENTER,478,13,31,101,sec>10?PAPER:0xff6655,s);
        snprintf(s,sizeof s,"Rd %d / %d",m->round+1,m->rounds);
        kb_label(v,CENTER,480,55,16,104,BRASS,s);
    }
    if (m->spar) {
        if (g->ranges) {
            for (int i=0;i<2;i++) {
                int x=m->p[i].x,y=441+i*10;
                bool jab=school && !g->school.index;
                int d=jab?kb_start_reach(m->p+i,STRAIGHT):
                      kb_reach(m->p+i,m->p[i].move?m->p[i].move:STRAIGHT);
                unsigned color=jab && kb_jab_in_range(g)?MINT:i?BLUE:RED;
                kf_box(v,i?x-d:x,y,d,4,color,232);
                kf_box(v,i?x-d:x+d,y-7,3,15,jab?color:PAPER,250);
                if (jab) kf_box(v,m->p[1].x-2,y-9,4,20,PAPER,255);
                if (school) break;
            }
        }
        if (school) { school_hud(v,g); return; }
        const kf_labels *k=kf_controls(g->layout[0],0);
        snprintf(s,sizeof s,"%s  %s",k->mode,kb_dummy[g->dummy]);
        kb_label(v,CENTER,480,482,17,270,BRASS,s);
        snprintf(s,sizeof s,"%s  Range   %s  Reset",k->boxes,k->reset);
        kb_label(v,CENTER,480,510,14,270,PAPER,s);
    } else if (g->mode==ATTRACT) {
        kb_label(v,CENTER,480,485,18,247,BRASS,"Ringside demo");
        kb_label(v,CENTER,480,511,14,248,PAPER,"Press a key to play");
    } else {
        kb_label(v,CENTER,480,483,17,240,PAPER,kb_venues[g->venue]);
        kb_label(v,CENTER,480,510,13,247,DIM,g->layout[0]==KF_PAD?
                 "Start   Menu":"Esc  Menu   /   F1  Moves");
    }
}

static void count_panel(kf_paint *v,const kb_game *g)
{
    const kb_match *m=kb_view(g);
    int beat=m->phase_time/KB_COUNT_BEAT;
    char n[48];
    kf_slab(v,350,102,238,36,11,DEEP,244);
    kf_type(v,CENTER,476,110,20,BRASS,beat?"Beat the count":"Down!     1");
    if (beat) {
        snprintf(n,sizeof n,"%d",beat+1);
        kb_label(v,CENTER,477,152,68,130,PAPER,n);
    }
    kf_box(v,0,439,960,101,DEEP,255);
    for (int i=0;i<2;i++) {
        const kb_boxer *p=m->p+i;
        int x=i?719:240;
        if (!(m->down&(1<<i))) {
            kb_label(v,CENTER,x,475,21,403,i?BLUE:RED,p->rise?"Back up":"Neutral corner");
            continue;
        }
        bool cpu=g->mode==ATTRACT || (i && g->mode!=LOCAL);
        const kf_labels *k=kf_controls(g->layout[i],i);
        snprintf(n,sizeof n,"Tap %s in green",k->hand);
        kb_label(v,CENTER,x,448,19,372,i?BLUE:0xff6565,cpu?"CPU recovery":n);
        int window=kb_count_window(p);
        kb_lane(v,x-169,480,338,kb_count_cursor(m),KB_COUNT_BEAT/2,window,window,p->attempt==beat);
        for (int j=0;j<p->target;j++)
            kb_star(v,x-p->target*14+14+j*28,520,11,j<p->rise?BRASS:0x485879);
    }
}

static void corner_panel(kf_paint *v,const kb_game *g)
{
    const kb_match *m=kb_view(g);
    char s[90];
    kf_box(v,0,0,960,540,DEEP,195);
    snprintf(s,sizeof s,"Round %d complete",m->round+1);
    kb_object(v,BELL,484-kf_width(38,s)/2,86,74);
    kb_label(v,CENTER,521,35,38,780,BRASS,s);
    for (int i=0;i<2;i++) {
        int x=i?499:39,cx=x+211;
        unsigned ink=i?BLUE:0xff5564;
        kf_box(v,x,106,422,336,NAVY,244);
        kf_box(v,x,106,422,5,ink,255);
        const kb_boxer *p=m->p+i;
        kb_label(v,CENTER,cx,129,25,392,ink,kf_cast[p->id].name);
        snprintf(s,sizeof s,"Health %d%%    Stamina %d%%",p->hp*100/p->max_hp,p->gas*100/KB_GAS);
        kb_label(v,CENTER,cx,172,16,387,PAPER,s);
        int spot=x+(i?323:99);
        kb_shadow(v,spot,349,73);
        kb_sprite(v,p->id,STOOL,i,spot,347,174,0);
        for (int j=0;j<KB_BREAKS;j++) {
            kb_rect r=kb_treatment(i,j);
            bool selected=m->choice[i]==j;
            kf_slab(v,r.x,r.y,r.w,r.h,10,selected?BRASS:DEEP,255);
            if (selected) kf_type(v,CENTER,r.x+r.w/2+5,r.y+10,kc_fit(20,197,kb_corners[j]),
                                  DEEP,kb_corners[j]);
            else kb_label(v,CENTER,r.x+r.w/2+5,r.y+10,20,197,PAPER,kb_corners[j]);
        }
        kb_label(v,CENTER,cx,367,15,391,IVORY,kb_breaks[m->choice[i]]);
        const kf_labels *k=kf_controls(g->layout[i],i);
        snprintf(s,sizeof s,"%s / %s    %s   Confirm",k->up,k->down,k->hand);
        kb_label(v,CENTER,cx,404,18,390,p->ready?MINT:BRASS,p->ready?"Ready":
                 (i && g->mode!=LOCAL) || g->mode==ATTRACT?"CPU corner":s);
    }
    const kb_judge *judge=m->cards[m->round].judge;
    snprintf(s,sizeof s,"Judges    %d-%d    /    %d-%d    /    %d-%d",
             judge[0].points[0],judge[0].points[1],judge[1].points[0],judge[1].points[1],
             judge[2].points[0],judge[2].points[1]);
    kb_label(v,CENTER,480,463,19,710,IVORY,s);
    snprintf(s,sizeof s,"Bell in %d",(12*KF_HZ-m->phase_time+59)/60);
    kb_footer(v,"Choose one corner treatment",s);
}

static void ring(kf_paint *v,const kb_game *g)
{
    const kb_match *m=kb_view(g);
    backdrop(v,g);
    if (m->phase==CORNER) { corner_panel(v,g); return; }
    int last=m->last_side;
    if (m->p[0].move && !m->p[1].move) last=0;
    if (m->p[1].move && !m->p[0].move) last=1;
    player(v,g,1-last);
    player(v,g,last);
    for (int i=0;i<2;i++) {
        const kb_fx *fx=m->fx+i;
        if (!fx->time) continue;
        int id=m->p[1-i].id,dir=i?1:-1;
        kb_move kind=fx->move==SPECIAL?kb_roster[id].finisher:fx->move;
        kb_action pose=kb_shots[kind].pose;
        int height=punch_height(kb_height(id),kb_height(m->p[i].id),pose);
        kb_point hand=kb_glove(v,id,pose,height);
        int offset=reach_offset(hand,fx->distance,pose);
        kb_particles(v,fx->x+dir*(hand.x+offset)+v->dx,423+hand.y+v->dy,
                     13-fx->time,fx->force,dir,fx->color);
    }
    if (g->screen==REPLAY) {
        const kb_replay *r=&g->replay;
        char text[64];
        kf_box(v,0,0,KF_W,67,DEEP,241);
        kb_label(v,ALIGN_LEFT,26,17,32,330,BRASS,"Instant replay");
        snprintf(text,sizeof text,"Round %d  /  %s",m->round+1,
                 r->cursor==r->count-1?"End":r->paused?"Paused":"Half speed");
        kb_label(v,ALIGN_RIGHT,927,23,22,470,PAPER,text);
        kb_bar(v,53,467,854,10,r->cursor+1,r->count,BRASS,false);
        kb_footer(v,"Left / Right   Step    Enter   Play or pause","V   Restart     Esc   Back");
        return;
    }
    hud(v,g);
    if (m->phase==COUNTING) { count_panel(v,g); return; }
    if (m->phase==LIVE) return;
    char s[64];
    if (m->phase==FINISHED) {
        kb_label(v,CENTER,480,94,31,590,BRASS,kb_result(m));
        if (m->winner<0) snprintf(s,sizeof s,"Even fight");
        else snprintf(s,sizeof s,"%s wins",kf_cast[m->p[m->winner].id].name);
        kf_slab(v,164,399,618,61,14,DEEP,232);
        kb_label(v,CENTER,480,412,34,575,PAPER,s);
        return;
    }
    if (m->phase==INTRO && m->phase_time<57)
        snprintf(s,sizeof s,"Round %d",m->round+1);
    else snprintf(s,sizeof s,"Box!");
    int w=kf_width(43,s)+70;
    kf_slab(v,470-w/2,226,w,69,20,DEEP,230);
    kf_slab(v,470-w/2,294,w,4,1,BRASS,255);
    kf_head(v,CENTER,476,238,43,BRASS,s);
}

void kb_draw(kf_paint *v,const kb_game *g)
{
    v->motion=g->save.setting[MOTION]!=0;
    v->tick=g->tick;
    v->dx=v->dy=0;
    kb_screen s=g->screen==PAUSED?g->paused_from:g->screen;
    if (s==ARENA || s==REPLAY) ring(v,g);
    if (s==TRAIN) kb_drill_screen(v,g);
    if (g->screen!=TRAIN && g->screen!=ARENA && g->screen!=REPLAY) kb_menu(v,g);
    if (g->resume_ticks) {
        char text[48];
        const kf_labels *k=kf_controls(g->layout[0],0);
        kf_slab(v,338,177,259,137,20,DEEP,237);
        snprintf(text,sizeof text,"%d",(g->resume_ticks+29)/30);
        kb_label(v,CENTER,480,195,61,120,BRASS,text);
        snprintf(text,sizeof text,"%s   Resume now",k->ok);
        kb_label(v,CENTER,480,276,16,222,PAPER,text);
    }
    if (g->save_error) {
        kf_box(v,0,0,KF_W,18,DEEP,222);
        kf_type(v,CENTER,480,3,12,RED,"Records unavailable   /   Playing in memory");
    }
}
