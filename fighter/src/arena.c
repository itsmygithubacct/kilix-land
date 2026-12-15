#include "paint.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* All simulation geometry stays in world space. Camera motion is purely
 * cosmetic. The floor, shadows, effects and debug boxes share one origin. */
static int wave(unsigned time,int speed,int amount)
{
    return (int)(sinf((float)(time%3600u)*0.00174532925f*(float)speed)*(float)amount);
}

static void spark(kf_paint *v,int x,int y,int u,int w,int radius,
                  unsigned color,int alpha)
{
    int m=abs(u)+abs(w)+1;
    int dx=w*radius/m,dy=-u*radius/m;
    sr_fill_triangle(&v->canvas,(float)(x+dx),(float)(y+dy),(float)(x-dx),
                     (float)(y-dy),(float)(x+u),(float)(y+w),color,(float)alpha/255.f);
}

static void weather(kf_paint *v,int stage,unsigned t)
{
    if (!v->motion) return;
    uint32_t state=9879;
    if (stage==0) kf_glow(v,508+v->dx,108+v->dy,47,GOLD,74+wave(t,59,31));
    if (stage==1) {
        int pulse=wave(t,51,40);
        kf_glow(v,121+v->dx,75+v->dy,57,0xff38b8,76+pulse);
        kf_glow(v,911+v->dx,177+v->dy,52,0xff3389,84-pulse);
    }
    for (int i=0;i<(stage==1?112:38);++i) {
        unsigned r=kf_random(&state),dt=t+r%3600u;
        int x=(int)(r%1024u)-32+v->dx/2;
        int speed=(int)(kf_random(&state)%3u)+1;
        if (stage==1) {
            int y=(int)((dt*(unsigned)(speed+7))%574u)-32;
            x-=y/8;
            kf_line(v,x,y,x-2,y+8+speed*3,1,0xc3eaff,24+18*speed);
            if (y>422 && y<507 && i%2)
                sr_fill_ellipse(&v->canvas,(float)x,(float)y,6,1.1f,P2,.4f);
        } else {
            x+=wave(dt,13+speed*4,28);
            int y=(int)((dt*(unsigned)speed/2)%552u)-18;
            if (!stage) {
                y=494-y;
                kf_slab(v,x,y,2,2+speed,2,i%3?GOLD:0xff7428,145);
            } else if (stage==2) {
                kf_slab(v,x,y,2+speed,3,wave(dt,74,5),i%2?0xffcfed:IVORY,163);
            } else {
                kf_slab(v,x,y,3+speed,5,wave(dt,57,5),i%2?0xff541a:0xff9b28,185);
                kf_box(v,x+2,y-1,2,8,0x9c291a,109);
            }
        }
    }
}

static void effect(kf_paint *v,const kf_bout *b,const kf_effect *e)
{
    if (!e->life) return;
    unsigned col=kf_cast[b->p[e->side].id].color;
    int x=e->x+v->dx,y=KF_FLOOR-e->y+v->dy;
    int t=e->age,alpha=255-255*t/e->life;
    uint32_t random=e->seed;
    if (e->type==FX_DUST || e->type==FX_DASH) {
        if (!v->motion) return;
        for (int i=0;i<9;++i) {
            int rx=(int)(kf_random(&random)%106u)-53;
            int ry=(int)(kf_random(&random)%36u);
            if (e->type==FX_DUST) {
                kf_disc(v,x+rx*(6+t)/9,y-ry*t/14,4+t/2,IVORY,alpha/4);
            } else {
                kf_slab(v,x+rx-t*e->dir*3,y+ry*3-93,38,3,6,col,alpha/2);
            }
        }
        return;
    }
    if (e->type==FX_POWER || e->type==FX_RELEASE) {
        int r=26+t*5;
        sr_ring(&v->canvas,(float)x,(float)y,(float)r,4,col,(float)alpha/380.f);
        if (v->motion) {
            kf_glow(v,x,y,r,col,alpha/3);
            for (int i=0;i<13;++i) {
                int u=(int)(kf_random(&random)%161u)-80;
                int w=(int)(kf_random(&random)%120u)-60;
                kf_slab(v,x+u,y+w+66-6*t,3,9+abs(w)/2,3,col,alpha);
            }
        }
        return;
    }
    bool guard=e->type==FX_CHIP || e->type==FX_PARRY || e->type==FX_CLASH;
    bool big=e->type==FX_HEAVY || e->type==FX_BREAK;
    col=guard ? P2 : e->type==FX_BREAK ? 0xff5b8f : GOLD;
    int n=v->motion ? big?22:13 : 6;
    if (guard || big) {
        sr_ring(&v->canvas,(float)x,(float)y,(float)(21+4*t),3,col,(float)alpha/305.f);
    }
    if (v->motion) kf_glow(v,x,y,big?86:56,col,alpha/2);
    for (int i=0;i<n;++i) {
        int u=(int)(kf_random(&random)%131u)-65;
        int w=(int)(kf_random(&random)%131u)-65;
        int m=big?12:8;
        int len=m*(e->life-t)/e->life+3;
        unsigned c=i%3 ? col : IVORY;
        spark(v,x+u*t/10,y+w*t/10,u*len/10,w*len/10,
              i%4==0 ? 10:5,c,alpha);
    }
    if (t<4) kf_disc(v,x,y,(big?21:12)-t*2,IVORY,alpha);
}

static void projectile(kf_paint *v,const kf_bout *b,const kf_shot *s)
{
    if (!s->life) return;
    const kf_profile *c=&kf_cast[b->p[s->owner].id];
    int x=s->x/KF_UNIT+v->dx,y=KF_FLOOR-s->y/KF_UNIT+v->dy;
    int d=s->vx>0?1:-1,r=s->radius;
    unsigned col=c->color;
    uint32_t state=v->motion ? 511u+b->tick/3u : 511u;
    kf_glow(v,x,y,r*3,col,150);
    for (int i=0;i<11;++i) {
        int offset=(int)(kf_random(&state)%(unsigned)(r*2))-r;
        int len=(int)(kf_random(&state)%54u)+17;
        spark(v,x,y+offset,-d*len,offset/2,8,i%2?col:IVORY,200);
    }
    if (c->skill==QUAKE) {
        for (int i=-2;i<=2;++i) {
            int u=x+i*r/2;
            spark(v,u,y+r,11*d,-r*2-23+abs(i)*14,r/3,col,255);
            spark(v,u,y+r,7*d,-r*2+abs(i)*11,r/5,IVORY,243);
        }
    } else {
        kf_disc(v,x,y,r,col,255);
        kf_disc(v,x+d*3,y,r*2/3,IVORY,255);
        sr_ring(&v->canvas,(float)x,(float)y,(float)(r+6),2,col,.92f);
        if (c->skill==ECHO) {
            kf_disc(v,x,y,r/3,col,255);
            sr_ring(&v->canvas,(float)x,(float)y,(float)(r+12),2,IVORY,.76f);
        }
    }
}

static void shadow(kf_paint *v,const kf_actor *p)
{
    float x=(float)(p->x/KF_UNIT+v->dx),y=(float)(KF_FLOOR+v->dy);
    int r=kf_cast[p->id].height*2/5-p->y/(KF_UNIT*5);
    if (p->action==DOWNED) r+=25;
    sr_fill_ellipse(&v->canvas,x,y+1,(float)(r+12),14,INK,.19f);
    sr_fill_ellipse(&v->canvas,x,y,(float)r,11,INK,.40f);
    if (!p->y) sr_fill_ellipse(&v->canvas,x,y,(float)(r-10),6,INK,.47f);
}

static void fighter(kf_paint *v,const kf_bout *b,int i)
{
    const kf_actor *p=b->p+i;
    const kf_profile *c=kf_cast+p->id;
    kf_pose pose=kf_actor_pose(p);
    int dir=p->action==SWING ? p->attack_dir:p->dir;
    int x=p->x/KF_UNIT+v->dx,base=KF_FLOOR-p->y/KF_UNIT+v->dy;
    int h=c->height;
    if (v->motion) {
        if (pose==READY || pose==BLOCK || pose==DUCK) {
            h+=wave(b->tick+(unsigned)p->id*9u,54,4);
            x+=wave(b->tick,54,2)*dir;
        }
        if (p->action==WALK) base-=abs(wave((unsigned)p->tick,225,4));
    }
    if (p->action==DASH || (p->move>=SIGNATURE && abs(p->vx)>48)) {
        if (v->motion) for (int j=3;j>0;--j)
            kf_sprite(v,p->id,pose,dir,x-j*p->vx/9,base,h,118-25*j,c->color,193);
    }
    bool twin=i && p->id==b->p[0].id;
    unsigned tint=P2;
    int blend=twin?91:0;
    if (p->parry || p->armored || twin) {
        unsigned light=twin ? P2:p->armored ? GOLD:IVORY;
        kf_sprite(v,p->id,pose,dir,x-3*dir,base+2,h+6,210,light,256);
    }
    if (p->move>=SIGNATURE && kd_frame(p->tech.time,(unsigned)p->tick)==KD_STARTUP) {
        kf_glow(v,x+dir*30,base-h/2,97,c->color,145);
    }
    if (v->motion && b->freeze && (pose==HURT || pose==FLOOR)) {
        tint=IVORY;
        blend=117;
    }
    kf_sprite(v,p->id,pose,dir,x,base,h,255,tint,blend);
    if (p->move>=SIGNATURE && !p->tech.shots &&
        kd_frame(p->tech.time,(unsigned)p->tick)==KD_ACTIVE) {
        int u=x+dir*p->tech.reach*3/4;
        int y=base-(p->tech.base+p->tech.top)/2;
        int dy=c->skill==SPIRAL?72:10;
        kf_glow(v,u,y,49,c->color,112);
        spark(v,u,y,-67*dir,dy,12,c->color,198);
        spark(v,u,y,-55*dir,dy,6,IVORY,227);
    }
    if (p->id==b->p[1-i].id || (b->phase==INTRO && b->phase_tick<61)) {
        int y=kf_clamp(base-h-36,79,KF_FLOOR);
        kf_slab(v,x-18,y,33,18,4,INK,233);
        kf_type(v,CENTER,x,y+3,12,i?P2:0xff795a,i?"P2":"P1");
        spark(v,x,y+17,0,8,6,i?P2:P1,255);
    }
}

/* Mirror the HUD geometry, leaving portraits and letterforms readable. */
static void bar(kf_paint *v,int i,int x,int y,int w,int h,int tilt,unsigned c,int a)
{
    if (w<=0) return;
    kf_slab(v,i?KF_W-x-w:x,y,w,h,i?-tilt:tilt,c,a);
}

static void side_hud(kf_paint *v,const kf_arcade *a,int i)
{
    const kf_bout *b=&a->bout;
    const kf_actor *p=b->p+i;
    const kf_profile *c=kf_cast+p->id;
    unsigned col=i?P2:P1,bright=i?0x8cffff:0xffac44;
    const char *label=a->screen==DEMO?"CPU":!i?"P1":b->training?"LAB":
                      a->mode==LOCAL?"P2":"CPU";
    int align=i ? ALIGN_RIGHT : ALIGN_LEFT;
    bar(v,i,-24,12,454,57,15,INK,230);
    bar(v,i,-22,17,105,58,13,col,255);
    bar(v,i,-20,15,98,57,12,INK,255);
    bar(v,i,-20,16,97,55,11,col,96);
    kf_avatar(v,p->id,i?KF_W-77:15,10,62,i?-1:1);
    kf_type(v,align,i?KF_W-102:102,19,16,bright,label);
    kf_type(v,align,i?KF_W-147:147,18,17,IVORY,c->name);
    for(int j=0;j<2 && !b->training;++j) {
        bool won=(int)b->rounds.wins[i]>j;
        bar(v,i,406-j*21,20,14,13,4,won ? GOLD:MUTED,won?255:98);
        if (!won) bar(v,i,409-j*21,22,9,9,2,INK,255);
    }
    int life=330*p->life/c->life,trail=330*p->trailing/c->life;
    bar(v,i,92,39,334,20,6,0x5f526b,255);
    bar(v,i,94,41,330,16,5,0x302236,255);
    bar(v,i,94,41,trail,16,5,0xffebbe,255);
    bar(v,i,94,41,life,16,5,p->life<c->life/5 ? 0xe12743:col,255);
    bar(v,i,96,41,life,9,3,bright,209);
    bar(v,i,98,41,life,3,1,IVORY,126);
    for (int n=1;n<10;++n) bar(v,i,94+n*33,53,1,4,1,INK,150);
    bar(v,i,92,61,216,4,2,0x493c56,255);
    bar(v,i,92,61,216*p->guard/KF_MAX_GUARD,4,2,
        p->guard<26 ? P1:IVORY,231);
    if (b->phase==LIVE && (p->combo_ticks || p->notice_ticks)) {
        int y=89;
        if (p->combo>1 && p->combo_ticks) {
            char text[32];
            snprintf(text,sizeof text,"%d HITS",p->combo);
            bar(v,i,-15,y-4,164,38,14,INK,174);
            kf_head(v,align,i?929:31,y,29,GOLD,text);
            y+=39;
        }
        if (p->notice_ticks) {
            int w=kf_width(18,p->notice);
            bar(v,i,-15,y-3,w+57,24,8,INK,183);
            kf_head(v,align,i?929:31,y,18,IVORY,p->notice);
        }
    }

    bool max=p->power==KF_MAX_POWER;
    bar(v,i,-18,479,350,49,17,INK,221);
    bar(v,i,-15,481,28,45,15,col,255);
    kf_type(v,align,i?925:35,487,14,max?GOLD:IVORY,c->special);
    kf_type(v,i?ALIGN_LEFT:ALIGN_RIGHT,i?637:323,487,14,max?GOLD:
            p->special_wait?MUTED:bright,max?"SUPER":p->special_wait?"WAIT":"READY");
    bar(v,i,30,507,287,13,4,0x42415b,255);
    int charge=287*p->power/KF_MAX_POWER;
    bar(v,i,30,507,charge,13,4,max?GOLD:col,255);
    bar(v,i,32,507,charge,5,2,max?IVORY:bright,192);
    for (int n=1;n<=9;++n) bar(v,i,30+n*287/10,507,2,13,4,INK,199);
}

static void boxes(kf_paint *v,kd_box r,unsigned col)
{
    if (r.left>=r.right || r.bottom>=r.top) return;
    float x=(float)(r.left+v->dx),y=(float)(KF_FLOOR-r.top+v->dy);
    float w=(float)(r.right-r.left), h=(float)(r.top-r.bottom);
    sr_fill_rect(&v->canvas,x,y,w,h,col,.19f);
    sr_stroke_rect(&v->canvas,x,y,w,h,2,col,.93f);
}

static void hud(kf_paint *v,const kf_arcade *a)
{
    const kf_bout *b=&a->bout;
    char text[96];
    side_hud(v,a,0);
    side_hud(v,a,1);
    kf_slab(v,442,8,76,66,0,INK,248);
    for (int i=0;i<2;++i) {
        bar(v,i,456,8,10,66,-21,INK,255);
        bar(v,i,452,9,4,63,-20,GOLD,255);
    }
    int secs=(b->clock+KF_HZ-1)/KF_HZ;
    snprintf(text,sizeof text,"%02d",secs);
    kf_head(v,CENTER,480,15,38,secs<=10?P1:IVORY,b->training?"--":text);
    snprintf(text,sizeof text,"RD %d",b->round);
    kf_type(v,CENTER,480,58,11,GOLD,b->training?"LAB":text);

    if (b->training) {
        const kf_actor *p=b->p;
        kf_slab(v,324,80,310,46,8,INK,226);
        snprintf(text,sizeof text,"%s    %d DMG    %d BEST",kf_move_name(p),p->last_damage,p->best_combo);
        kf_type(v,CENTER,480,87,13,IVORY,text);
        const kf_labels *k=kf_controls(a->layout[0],0);
        snprintf(text,sizeof text,"%s  Dummy  /  %s",k->mode,kf_dummies[a->dummy]);
        kf_caption(v,CENTER,480,104,GOLD,text);
        kf_slab(v,305,484,340,40,10,INK,227);
        snprintf(text,sizeof text,"%s  Reset     %s  Boxes     %s  Pause",k->reset,k->boxes,k->pause);
        kf_caption(v,CENTER,480,486,IVORY,text);
        kf_caption(v,CENTER,480,503,MUTED,"Hold left or right to reset at a wall");
    } else {
        kf_slab(v,363,490,226,30,10,INK,218);
        if (a->screen==DEMO) snprintf(text,sizeof text,"DEMO  /  PRESS START");
        else if (a->mode==ARCADE)
            snprintf(text,sizeof text,"ARCADE   %d/%d    %06d",a->leg+1,KF_LADDER,a->score);
        else if (a->mode==LOCAL) snprintf(text,sizeof text,"P1   %d   /   %d   P2",a->wins[0],a->wins[1]);
        else snprintf(text,sizeof text,"%s    /    %s",kf_stages[b->stage],kf_difficulties[a->save.setting[DIFFICULTY]]);
        kf_type(v,CENTER,480,498,14,GOLD,text);
    }
}

static void announce(kf_paint *v,const kf_bout *b)
{
    char text[64];
    const char *word=NULL;
    int h=62,y=173;
    unsigned col=GOLD;
    if (b->phase==INTRO && b->phase_tick<66) {
        snprintf(text,sizeof text,"ROUND %d",b->round);
        word=text;
        col=IVORY;
    } else if (b->phase==INTRO ||
               (!b->training && b->phase==LIVE && b->phase_tick<9)) {
        word="FIGHT!";
        h=81;
    } else if (b->phase==FINISH && b->phase_tick>5) {
        if (b->phase_tick<55) {
            word=b->timed_out?"TIME":b->result<0?"DOUBLE KO":"K.O.";
            h=80;
        } else {
            y=140;
            h=40;
            if (b->result<0) word="DRAW";
            else {
                const kf_actor *p=&b->p[b->result];
                snprintf(text,sizeof text,"%s WINS",kf_cast[p->id].name);
                word=p->life==kf_cast[p->id].life?"PERFECT":text;
            }
        }
    } else if (b->super_ticks) {
        const kf_actor *p=b->p+b->super_side;
        snprintf(text,sizeof text,"SUPER  /  %s",kf_cast[p->id].special);
        word=text;
        h=25;
        y=b->training?146:110;
    }
    if (!word) return;
    int w=kf_width(h,word);
    kf_stripe(v,465-w/2-h/3,y-9,w+30,h+19,INK);
    kf_head(v,CENTER,480,y,h,col,word);
}

void kf_arena(kf_paint *v,const kf_arcade *a)
{
    const kf_bout *b=&a->bout;
    int pan=0,tilt=0;
    if (v->motion) {
        int center=(b->p[0].x+b->p[1].x)/(2*KF_UNIT);
        pan=(480-center)/14;
        tilt=(b->p[0].y+b->p[1].y)/(34*KF_UNIT);
        if (b->shake) {
            v->dx=(b->tick%2u?1:-1)*b->shake/2;
            v->dy=(b->tick%3u?1:-1)*b->shake/3;
        }
    }
    kf_scene(v,b->stage,pan+v->dx,tilt+v->dy);
    weather(v,b->stage,b->tick);
    if (b->super_ticks && v->motion) {
        kf_box(v,0,0,KF_W,KF_H,INK,65+b->super_ticks*3);
    }
    for(int i=0;i<2;++i) shadow(v,b->p+i);
    int front=b->p[0].action==SWING || b->p[1].action==DOWNED ? 0:1;
    fighter(v,b,1-front);
    fighter(v,b,front);
    for (int i=0;i<KF_SHOTS;++i) projectile(v,b,b->shot+i);
    for (int i=0;i<KF_FX;++i) effect(v,b,b->effects+i);
    if (b->flash && v->motion) kf_box(v,0,0,KF_W,KF_H,IVORY,b->flash*16);
    if (b->training && a->boxes) {
        for (int i=0;i<2;++i) {
            boxes(v,kf_hurt_box(b->p+i),0x37ffad);
            boxes(v,kf_hit_box(b->p+i),P1);
        }
        for (int i=0;i<KF_SHOTS;++i) boxes(v,kf_shot_box(b->shot+i),GOLD);
    }
    hud(v,a);
    announce(v,b);
}

void kf_draw(kf_paint *v,const kf_arcade *a)
{
    v->tick=a->tick;
    v->dx=v->dy=0;
    v->motion=a->save.setting[MOTION]!=0;
    sr_canvas_reset_clip(&v->canvas);
    if (a->screen==ARENA || a->screen==DEMO || a->screen==BREAK)
        kf_arena(v,a);
    if (a->screen!=ARENA && a->screen!=DEMO) kf_menus(v,a);
}
