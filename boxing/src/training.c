#include "draw.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void rope(kf_paint *v,int x,int y,int h,double phase)
{
    /* Project an arc spinning about the line between the two wrists.
     * A narrow horizontal component gives the rope depth at mid-swing. */
    int left=x-h*18/100,right=x+h*23/100;
    int hand=y-h*41/100;
    int px=left,py=hand;
    double radius=cos(phase)>0?h*.43+28:h*.58+16;
    for (int j=1;j<=66;j++) {
        double t=j/66.,arc=sin(t*3.1415926536);
        double spread=sin(t*6.2831853072);
        int u=left+(int)((right-left)*t-52*spread+arc*115*sin(phase));
        int w=hand+(int)(arc*radius*cos(phase));
        kf_line(v,px,py,u,w,5,DEEP,235);
        kf_line(v,px,py,u,w,3,BRASS,255);
        kf_line(v,px,py,u,w,1,PAPER,255);
        px=u;
        py=w;
    }
    kf_line(v,left,hand,left+15,hand-10,8,NAVY,255);
    kf_line(v,right,hand,right-9,hand-12,8,NAVY,255);
}

static void gear(kf_paint *v,const kb_game *g)
{
    const kb_gym *d=&g->gym;
    int id=g->fighter[0],h=kb_height(id);
    int x=d->lesson==ROPE?300:d->lesson==DEFENSE?185:212;
    int y=422;
    int target=d->period/2,delta=d->tick-target;
    double phase=6.2831853072*(delta-8)/d->period;
    int jump=d->jump?(int)(39*sin(d->jump*3.1415926536/22)):0;
    if (d->lesson!=DEFENSE) kb_shadow(v,x,y,100-jump/3);
    if (d->lesson==HEAVY || d->lesson==SPEED) {
        bool heavy=d->lesson==HEAVY;
        int age=(heavy?14:13)-d->action;
        int dx=0;
        if (v->motion && d->action) dx=(int)(sin(age*(heavy?.23:.71))*
                                         d->action*(heavy?2.3:3.1));
        kb_action pose=d->action?d->pose:STANCE;
        if (!heavy && pose==DRIVE_IN) pose=ARC;
        kb_point lead=kb_glove(v,id,LEAD,h);
        int bag=x+(heavy?215:lead.x+24)+dx;
        int bottom=y+lead.y+33;
        if (heavy) {
            for (int i=-1;i<=1;i+=2) {
                kf_line(v,x+222,52,bag+i*31,142,7,DEEP,255);
                kf_line(v,x+222,52,bag+i*31,142,2,IVORY,189);
            }
            kb_shadow(v,bag,435,66);
            kb_object(v,SANDBAG,bag,388,276);
        } else {
            kf_box(v,293,103,234,14,0x241c28,255);
            kf_box(v,295,106,230,5,0xbe7146,255);
            kf_box(v,394,32,23,71,DEEP,255);
            kf_line(v,408,115,bag,bottom-93,9,DEEP,255);
            kf_line(v,408,115,bag,bottom-93,3,DIM,255);
            kb_object(v,PEAR,bag,bottom,113);
        }
        kb_point glove=kb_glove(v,id,pose,h);
        int edge=bag-(heavy?55:24);
        int follow=d->action?kf_clamp(edge-x-glove.x+5,-18,98):0;
        kb_sprite(v,id,pose,0,x+follow,y,h,0);
        if (d->action) kb_particles(v,x+follow+glove.x,y+glove.y,age,
                                    heavy?2:1,1,d->rating==WRONG?RED:BRASS);
    } else if (d->lesson==ROPE) {
        if (sin(phase)<0) rope(v,x,y-jump,h,phase);
        kb_sprite(v,id,d->jump?ROPE_AIR:ROPE_READY,0,x,y-jump,h,0);
        if (sin(phase)>=0) rope(v,x,y-jump,h,phase);
    } else {
        int other=id==5?1:5,coach_x=x+227;
        int athlete_x=x,coach_h=kb_height(other);
        int age=18-d->flash;
        bool hit=d->rating==BONUS && d->flash>5;
        kb_point hand={0};
        kb_action coach=STANCE;
        if (delta>=-18 && delta<0) coach=d->answer==1?BOB:LOAD;
        if (hit) {
            if (d->pose==HIGH_CROSS || d->pose==LIFT) h=h*9/10;
            hand=kb_glove(v,id,d->pose,h);
            athlete_x+=kf_clamp(194-hand.x,0,140);
            if (age>=5) coach=d->pose==DIG?FOLDED:ROCKED;
        } else if (delta>=0 && delta<11) {
            coach=d->answer==1?DIG:LEAD;
            coach_x-=kf_clamp(182-kb_glove(v,other,coach,coach_h).x,0,80);
        }
        kb_shadow(v,athlete_x,y,95);
        kb_shadow(v,coach_x,y,95);
        kb_sprite(v,other,coach,1,coach_x,y,coach_h,hit&&v->motion&&age<5?64:0);
        kb_sprite(v,id,d->pose,0,athlete_x,y,h,0);
        if (hit) kb_particles(v,athlete_x+hand.x,y+hand.y,age,2,1,BRASS);
    }
}

static void sequence(kf_paint *v,const kb_gym *d,const kf_labels *k)
{
    int x=751;
    kb_label(v,CENTER,x,117,17,316,BRASS,"Bag combination");
    for (int i=0;i<d->length;i++) {
        kb_move move=d->chain[i];
        int y=152+i*42;
        bool current=i==d->cursor;
        unsigned ink=current?DEEP:i<d->cursor?MINT:IVORY;
        kf_slab(v,605,y,284,36,10,current?BRASS:NAVY,255);
        const char *prefix=move==BODY?k->down:move==UPPER?k->up:NULL;
        const char *punch=move==REAR?k->foot:move==HOOK || move==UPPER?k->art:k->hand;
        char command[24];
        snprintf(command,sizeof command,"%s%s%s",prefix?prefix:"",prefix?" + ":"",punch);
        kf_type(v,ALIGN_LEFT,625,y+9,kc_fit(18,103,command),ink,command);
        kf_type(v,ALIGN_RIGHT,876,y+9,18,ink,kb_shots[move].name);
    }
    kb_label(v,CENTER,x,374,17,296,PAPER,"Follow the gold row");
    kb_bar(v,621,407,258,10,d->period-d->tick,d->period,BRASS,false);
}

static void rhythm(kf_paint *v,const kb_gym *d,const kf_labels *k)
{
    bool defense=d->lesson==DEFENSE,skip=d->lesson==ROPE;
    int x=750,delta=d->tick-d->period/2;
    bool rest=defense && !d->counter && delta>0;
    char action[48],hint[64];
    const char *cue=skip?"Up in green":"Hit in green";
    if (defense) {
        if (d->counter || rest) {
            snprintf(action,sizeof action,"%s",rest?"Reset":"Punch back!");
            cue=rest?"Watch for the next cue":"Any punch";
            snprintf(hint,sizeof hint,"%s",rest?"Next defense":"Counter before time runs out");
        } else {
            const char *button=d->answer==3?k->up:d->answer==2?k->down:k->guard;
            snprintf(action,sizeof action,"%s%s%s   %s",d->answer==1?k->down:"",
                     d->answer==1?" + ":"",button,kb_defend[d->answer]);
            cue=d->answer==3?"Tap in green":"Hold through the line";
            snprintf(hint,sizeof hint,"Impact at the white line");
        }
    } else if (skip) {
        snprintf(action,sizeof action,"Jump");
        snprintf(hint,sizeof hint,"Tap %s",k->up);
    } else {
        snprintf(action,sizeof action,"%s   %s",d->beat%2?k->foot:k->hand,d->beat%2?"Cross":"Jab");
        snprintf(hint,sizeof hint,"%s / %s",k->hand,k->foot);
    }
    kb_label(v,CENTER,x,123,18,300,BRASS,defense?"Read the coach":skip?"Clear the rope":"Alternate hands");
    kb_label(v,CENTER,x,179,36,300,IVORY,action);
    kb_label(v,CENTER,x,254,17,306,rest?DIM:MINT,cue);
    if (d->counter) kb_bar(v,x-140,300,280,21,d->counter,30,MINT,false);
    else if (rest) kb_bar(v,x-140,300,280,21,d->tick,d->period,DIM,false);
    else kb_lane(v,x-140,300,280,delta,d->period/2,kb_window(d),defense?0:kb_window(d),d->attempted);
    kb_label(v,CENTER,x,375,19,296,PAPER,hint);
}

void kb_drill_screen(kf_paint *v,const kb_game *g)
{
    const kb_gym *d=&g->gym;
    char s[84];
    kf_scene(v,0,0,0);
    gear(v,g);
    kf_slab(v,556,94,368,350,16,DEEP,233);
    kf_slab(v,556,94,5,350,16,BRASS,255);
    const kf_labels *k=kf_controls(g->layout[0],0);
    if (d->lesson==HEAVY) sequence(v,d,k);
    else rhythm(v,d,k);
    kf_box(v,0,0,960,77,DEEP,240);
    kf_box(v,0,76,960,3,BRASS,255);
    kb_label(v,ALIGN_LEFT,26,10,17,332,BRASS,"Switchyard gym");
    kb_label(v,ALIGN_LEFT,25,35,28,328,PAPER,kb_lessons[d->lesson]);
    int time=kf_clamp(d->time,0,KB_DRILL_TICKS);
    snprintf(s,sizeof s,"0:%02d",(KB_DRILL_TICKS-time+59)/60);
    kb_label(v,CENTER,480,15,34,183,IVORY,s);
    kb_bar(v,401,57,159,8,KB_DRILL_TICKS-time,KB_DRILL_TICKS,BRASS,false);
    snprintf(s,sizeof s,"Score   %d",d->score);
    kb_label(v,ALIGN_RIGHT,933,10,25,321,MINT,s);
    snprintf(s,sizeof s,"Streak   %d   /   Best   %d",d->streak,g->best_before);
    kb_label(v,ALIGN_RIGHT,934,48,15,337,PAPER,s);
    if (d->flash) {
        unsigned color=d->rating==GOOD || d->rating==PERFECT || d->rating==BONUS?MINT:0xff6d58;
        kf_slab(v,181,104,234,41,13,DEEP,226);
        kb_label(v,CENTER,302,113,23,207,color,kb_marks[d->rating]);
    }
    if (d->time<0) {
        kf_slab(v,142,213,275,72,24,DEEP,236);
        kb_label(v,CENTER,290,230,35,245,BRASS,d->time<-30?"Get ready":"Go!");
    }
    int medal=kb_medal((int)d->lesson,d->score);
    if (medal==3) snprintf(s,sizeof s,"Gold medal");
    else snprintf(s,sizeof s,"%s at %d",kb_medals[medal+1],kb_goals[d->lesson][medal]);
    kb_label(v,CENTER,744,465,18,325,PAPER,s);
    kb_label(v,CENTER,281,465,18,493,PAPER,kf_cast[g->fighter[0]].name);
    snprintf(s,sizeof s,"%s   Restart     %s   Menu",k->reset,k->pause);
    kb_footer(v,kb_drill_hint[d->lesson],s);
}
