#include "draw.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* All mat graphics use the same projection as the two foot pivots. The
 * ropes sit 40 world units beyond the walk limit, just outside the boots. */
enum { FLOOR_Y=344, HALF=384, EDGE=133 };
typedef struct screen_point { int x,y,s; } screen_point;

static screen_point project(const kf_paint *v,kd_point p)
{
    int scale=1000+6*p.y/(5*U);
    return (screen_point){KF_W/2+v->dx+p.x*scale/(1000*U),
                          FLOOR_Y+v->dy+p.y/U,scale};
}

static screen_point at(const kf_paint *v,int x,int y)
{
    return project(v,(kd_point){x*U,y*U});
}

static void segment(kf_paint *v,screen_point a,screen_point b,int w,unsigned c,int alpha)
{
    kf_line(v,a.x,a.y,b.x,b.y,w,c,alpha);
}

static void oval(kf_paint *v,int x,int y,int w,int h,unsigned color,int alpha)
{
    sr_fill_ellipse(&v->canvas,(float)x,(float)y,(float)w,(float)h,
                    color,(float)alpha/255.f);
}

static int wave(unsigned t,int amount,int rate)
{
    return (int)((float)amount*sinf((float)(t%3600u)*.00174532925f*(float)rate));
}

static void crowd(kf_paint *v,const kw_match *m)
{
    int t=v->motion?wave(v->tick,2,23):0;
    int dx=v->dx,dy=kf_clamp(v->dy,-10,14);
    sr_clear(&v->canvas,INK);
    sr_blit(&v->canvas,&v->scene[m->stage],-32+dx,-18+dy+t);
    /* Sloping tiers and the LED ribbon at ringside. */
    int seat=308+dy+t;
    for (int i=0;i<2;++i) {
        int x=i?818:0;
        kf_box(v,x,seat,143,13,0x060a18,255);
        kf_box(v,x,seat+2,143,2,stage_colors[m->stage],255);
        for (int j=0;j<14;++j)
            kf_slab(v,x+j*11,seat+6,8,5,3,j%2?stage_colors[m->stage]:PEARL,170);
        for (int row=0;row<5;++row) {
            kf_box(v,x,seat+14+row*37,143,34,row%2?NAVY:0x141436,237);
            kf_box(v,x,seat+15+row*37,143,1,stage_colors[m->stage],140);
        }
    }
    kf_box(v,0,0,KF_W,seat,0x0d102a,m->stage==2?72:50);
    if (!v->motion) return;
    uint32_t state=49727;
    for (int i=0;i<35;++i) {
        uint32_t r=kf_random(&state);
        int x=dx+(int)(r%950),y=dy+147+(int)(r/100%103);
        int a=(int)((v->tick+r)%(m->roar?79u:204u));
        if (a>=8) continue;
        kf_glow(v,x,y,14,0xbaffff,165-a*19);
        kf_line(v,x-11+a,y,x+11-a,y,1,PEARL,230-27*a);
        kf_line(v,x,y-9+a,x,y+9-a,1,PEARL,230-27*a);
    }
    for (int side=-1;side<=1;side+=2) {
        int x=480+side*(245+wave(v->tick,79,19));
        kf_slab(v,x,0,37,260,side*191,0xe0f7ff,12);
        kf_slab(v,x+61,0,6,260,side*191,0xe0f7ff,16);
    }
}

static const unsigned border[]={0x7c2634,0x312477,0x146462,0x2b3881};

static void paint_mat(kf_paint *v,int stage)
{
    static const unsigned cloth[]={0xf3dbbf,0xc0d7ff,0xd5f1e5,0xd5d9ff};
    unsigned edge=border[stage];
    screen_point o=at(v,0,0);
    /* Shaded canvas with woven texture and a stitched outer hem. */
    for (int y=-EDGE-6;y<=EDGE+6;++y) {
        screen_point l=at(v,-HALF-10,y);
        int row=l.y;
        unsigned color=sr_mix(cloth[stage],0x465582,.12f+.34f*(float)(y*y)/(EDGE*EDGE));
        if (y%2) color=sr_scale_rgb(color,.972f);
        int w=o.x-l.x;
        kf_box(v,l.x,row,2*w,1,INK,255);
        kf_box(v,l.x+3,row,2*w-6,1,edge,255);
        if (abs(y)<=EDGE-6) {
            kf_box(v,l.x+13,row,2*w-26,1,PEARL,202);
            kf_box(v,l.x+16,row,2*w-32,1,color,255);
            for (int j=0;j<7;++j) {
                int trim=17+j*13;
                kf_box(v,l.x+trim,row,13,1,edge,107-14*j);
                kf_box(v,o.x+w-trim-13,row,13,1,edge,107-14*j);
            }
        }
    }
    for (int i=-1;i<=1;i+=2) {
        segment(v,at(v,-HALF+12,i*(EDGE-12)),at(v,HALF-12,i*(EDGE-12)),2,edge,196);
        segment(v,at(v,i*(HALF-17),-EDGE+11),at(v,i*(HALF-17),EDGE-11),2,edge,196);
        for (int j=-2;j<=2;++j) {
            int x=i*(278+abs(j)*8);
            screen_point s=at(v,x,j*25);
            kw_star(v,s.x,s.y,j==0?11:7,edge,90);
        }
        for (int j=0;j<4;++j) {
            screen_point s=at(v,i*(338-j*9),-EDGE+18);
            segment(v,s,at(v,i*(HALF-14),-EDGE+36+j*7),4,edge,113);
            segment(v,at(v,i*(338-j*9),EDGE-18),at(v,i*(HALF-14),EDGE-36-j*7),4,edge,113);
        }
    }
    oval(v,o.x,o.y,228,96,edge,68);
    oval(v,o.x,o.y,223,93,cloth[stage],165);
    oval(v,o.x,o.y,212,89,edge,64);
    oval(v,o.x,o.y,209,87,cloth[stage],165);
    kilix_asset_region badge=kilix_asset_atlas_cell(v->art+KF_LOGO,0,0);
    kf_stamp(v,badge,o.x-213,o.y-62,426,121,1,141,edge,63);
}

static void canvas(kf_paint *v,const kw_match *m)
{
    /* The trapezoid is opaque, including its ink border. Copy exactly
     * that span per scanline so the animated crowd shows on either side.
     * Camera tracking only translates the surface. */
    int stage=m->stage;
    if (v->layer_key!=stage+1) {
        kf_paint surface=*v;
        surface.canvas=v->layer;
        surface.dx=surface.dy=0;
        paint_mat(&surface,stage);
        v->layer_key=stage+1;
    }
    screen_point o=at(v,0,0);
    for (int row=-EDGE-6;row<=EDGE+6;++row) {
        screen_point l=at(v,-HALF-10,row);
        if (l.y<0 || l.y>=FLOOR_Y+EDGE+2) continue;
        int left=kf_clamp(l.x,0,KF_W),right=kf_clamp(2*o.x-l.x,0,KF_W);
        const uint32_t *src=v->layer.px+(FLOOR_Y+row)*KF_W+left-v->dx;
        memcpy(v->canvas.px+l.y*KF_W+left,src,(size_t)(right-left)*sizeof *src);
    }

    /* Vertical skirting beneath the front ropes. */
    unsigned edge=border[stage];
    int y=FLOOR_Y+EDGE+2;
    kf_box(v,0,y,KF_W,80,INK,255);
    kf_box(v,0,y+2,KF_W,5,edge,255);
    kf_box(v,0,y+2,KF_W,1,PEARL,200);
    kf_box(v,0,y+9,KF_W,47,NAVY,255);
    for (int i=0;i<49;++i)
        kf_slab(v,i*22-45,y+9,10,47,25,edge,i%5?83:166);
    for (int i=-1;i<=1;i+=2)
        for (int j=0;j<9;++j)
            kw_star(v,o.x+i*(183+31*j),y+32,j%3==0?9:6,stage_colors[stage],160);
    if (m->pair.kind==SEPARATE) kw_logo(v,425,y+5,110);
}

static void cable(kf_paint *v,screen_point a,screen_point b,int w,unsigned c)
{
    segment(v,a,b,w+3,0x0d1121,247);
    segment(v,a,b,w,sr_scale_rgb(c,.62f),255);
    --a.y;
    --b.y;
    segment(v,a,b,w-2,c,255);
    --a.y;
    --b.y;
    segment(v,a,b,1,PEARL,205);
}

static void post(kf_paint *v,int side,int depth)
{
    screen_point z=at(v,side*HALF,depth*EDGE);
    int x=z.x;
    int top=z.y-142*z.s/1000;
    int h=z.y-top+4;
    int w=16*z.s/1000;
    unsigned color=side<0?0xe22837:0x125bd4;
    kf_box(v,x-w,top,w*2,h,INK,255);
    kf_box(v,x-w+3,top+2,2*w-6,h-3,sr_scale_rgb(color,.62f),255);
    kf_box(v,x-w+5,top+2,w-2,h-3,color,255);
    kf_box(v,x-w+7,top+3,2,h-4,PEARL,125);
    oval(v,x,top,w,5,INK,255);
    oval(v,x,top,w-2,3,sr_mix(color,PEARL,.31f),255);
    for (int k=1;k<=3;++k) {
        int y=z.y-38*k*z.s/1000;
        kf_box(v,x-w-1,y-6,2*w+2,12,INK,255);
        kf_box(v,x-w+1,y-4,2*w-2,8,0xd58a2c,255);
        kf_box(v,x-w+1,y-3,2*w-2,2,SUN,255);
        kf_box(v,x-3,y-3,4,7,IVORY,223);
        int tx=x-side*w*2;
        sr_fill_round_rect(&v->canvas,(float)(tx-w-6),(float)(y-13),
                           (float)(w*2+12),26,6,INK,1);
        sr_fill_round_rect(&v->canvas,(float)(tx-w-4),(float)(y-11),
                           (float)(w*2+8),22,5,color,1);
        kf_box(v,tx-w,y-10,w*2,2,PEARL,151);
        kf_box(v,tx-w,y+7,w*2,3,INK,101);
        kw_star(v,tx,y,7,PEARL,235);
    }
}

static int wobble(const kf_paint *v,const kw_match *m,int edge)
{
    if (!v->motion || !(m->rope_dir&edge)) return 0;
    return wave((unsigned)m->rope_time,m->rope_time/3,428);
}

static void ropes(kf_paint *v,const kw_match *m,bool front)
{
    static const unsigned tones[]={0x2b66e2,0xffffff,0xf3293e};
    for (int level=3;level>=1;--level) {
        unsigned c=tones[level-1];
        screen_point l=at(v,-HALF,-EDGE),r=at(v,HALF,-EDGE);
        screen_point a=at(v,-HALF,EDGE),b=at(v,HALF,EDGE);
        l.y-=level*38*l.s/1000;
        r.y=l.y;
        a.y-=level*38*a.s/1000;
        b.y=a.y;
        if (!front) {
            screen_point center={(l.x+r.x)/2,l.y+3+wobble(v,m,KD_FAR),1000};
            cable(v,l,center,5,c);
            cable(v,center,r,5,c);
            for (int i=0;i<2;++i) {
                screen_point start=i?r:l,end=i?b:a;
                screen_point mid={(start.x+end.x)/2+wobble(v,m,i?KD_RIGHT:KD_LEFT),
                                  (start.y+end.y)/2+2,1000};
                cable(v,start,mid,6,c);
                cable(v,mid,end,6,c);
            }
        } else {
            /* Fade the near-side cables only where they cross a body.
             * Keep the corner posts and unoccupied lengths opaque. */
            int y=a.y+wobble(v,m,KD_NEAR);
            screen_point center[2]={project(v,m->p[0].pos),project(v,m->p[1].pos)};
            for (int x=a.x;x<b.x;x+=4) {
                int alpha=226;
                for (int i=0;i<2;++i) {
                    if (center[i].y<y-9) continue;
                    int fade=kf_clamp((abs(x-center[i].x)-102)*4,0,196);
                    if (alpha>fade+22) alpha=fade+22;
                }
                if ((m->pair.kind==COVER || m->pair.kind==SUBMISSION) && alpha<180) alpha/=2;
                kf_box(v,x,y-4,4,9,INK,alpha);
                kf_box(v,x,y-3,4,6,c,alpha);
                kf_box(v,x,y-2,4,1,PEARL,alpha*3/4);
            }
        }
    }
    for (int i=-1;i<=1;i+=2) post(v,i,front?1:-1);
}

static void footprints(kf_paint *v,const kw_match *m,bool debug)
{
    for (int i=0;i<2;++i) {
        const kw_fighter *p=&m->p[i];
        screen_point a=project(v,p->pos);
        int r=(p->state==DOWNED?91:65)*a.s/1000;
        int h=15*a.s/1000;
        oval(v,a.x,a.y+3,r+6,h+2,INK,62);
        oval(v,a.x,a.y+3,r,h,team_colors[i],182);
        oval(v,a.x,a.y+3,r-5,h-2,INK,175);
        if (debug) {
            kd_point size=kw_range(p,p->state==ATTACK?p->move:GRAB);
            int left=p->dir>0?0:-size.x;
            int right=p->dir>0?size.x:0;
            kd_point pos=p->pos;
            screen_point corners[]={
                project(v,(kd_point){pos.x+left,pos.y-size.y}),
                project(v,(kd_point){pos.x+right,pos.y-size.y}),
                project(v,(kd_point){pos.x+right,pos.y+size.y}),
                project(v,(kd_point){pos.x+left,pos.y+size.y})
            };
            for (int k=0;k<4;++k)
                segment(v,corners[k],corners[(k+1)%4],3,team_colors[i],240);
        }
    }
}

typedef struct view_pose {
    bool classic;
    int cell;
} view_pose;

static view_pose original(kf_pose pose)
{
    return (view_pose){true,(int)pose};
}

static view_pose wrestling(kw_pose pose)
{
    return (view_pose){false,(int)pose};
}

static view_pose linked_pose(const kw_match *m,int i)
{
    const kw_link *l=&m->pair;
    bool focus=l->owner==i;
    if (l->kind==COVER) return wrestling(focus?PRESS:FLAT);
    if (l->kind==SUBMISSION) {
        bool pulling=(l->correct&(1u<<l->owner))!=0;
        if (focus) return wrestling(l->age<10?PRESS:KNEEL);
        return wrestling(pulling?ARCH:FLAT);
    }
    if (l->kind==CLINCH) return wrestling(STANCE);
    if (l->kind==DRAG) return wrestling(focus?CROUCHED:FLAT);
    if (l->kind==TOSS) {
        kw_style style=wrestlers[m->p[l->owner].id].style;
        int step=l->age*12/l->duration;
        if (l->move==FINISHER && style==FLYER) {
            if (!focus) return wrestling(FLAT);
            return step<3?original(TUCK):wrestling(SPLASH);
        }
        if (!focus) return step<2?original(HURT):wrestling(ARCH);
        if (step<2) return wrestling(CROUCHED);
        if (step<9) return wrestling(HOIST);
        return wrestling(DRIVE_DOWN);
    }
    if (l->kind==WINDUP) {
        if (!focus) return original(HURT);
        if (l->move==KNEE_SMASH && l->duration-l->age<7) return original(KNEE);
        if (l->move==WHIP) return wrestling(l->age<12?CROUCHED:REACH);
        if (l->age>=l->duration-12) return wrestling(CROUCHED);
    }
    return wrestling(REACH);
}

static view_pose active_pose(const kw_match *m,int i)
{
    const kw_fighter *p=&m->p[i];
    if (m->pair.kind!=SEPARATE) return linked_pose(m,i);
    int t=p->age;
    switch(p->state) {
    case WALK: return wrestling((t/7)%2?STRIDE:STANCE);
    case SPRINT: case WHIPPED: return wrestling((t/5)%2?RUNNING:STRIDE);
    case BLOCKING: return original(BLOCK);
    case STAGGER: return original(HURT);
    case FALLING: return t<5?original(HURT):wrestling(ARCH);
    case DOWNED: return wrestling(FLAT);
    case RISING: return wrestling(t<7?PRESS:KNEEL);
    case RECOVER: return wrestling(t<10?DRIVE_DOWN:KNEEL);
    case CELEBRATE:
        if (m->phase_tick<24) return wrestling((m->phase_tick/6)%2?STRIDE:STANCE);
        return m->next_fall?original(WIN):wrestling(BELT);
    case ATTACK: {
        bool prep=t<kw_timing(p->move).startup;
        bool end=p->duration-t<8;
        switch(p->move) {
        case CHOP: return original(prep?WIND:end?READY:JAB);
        case FOREARM: return original(prep?WIND:end?READY:CROSS);
        case BIG_BOOT: return original(prep?KNEE:end?READY:KICK);
        case TACKLE: return wrestling(prep?RUNNING:end?STRIDE:SHOULDER);
        case GRAB: case SPECIAL: return wrestling(prep?CROUCHED:end?STANCE:REACH);
        case DIVE:
            if (t<14) return wrestling(PERCH);
            if (t<20) return original(TUCK);
            return wrestling(t<50?SPLASH:t<66?PRESS:KNEEL);
        case DROPKICK:
            if (t<6) return wrestling(PERCH);
            if (t<12) return original(TUCK);
            return wrestling(t<26?BOOTS:t<34?FLAT:KNEEL);
        case ELBOW:
            if (t<8) return wrestling(PERCH);
            if (t<16) return original(TUCK);
            return wrestling(t<27?DRIVE_DOWN:KNEEL);
        default: return wrestling(STANCE);
        }
    }
    default: return wrestling(STANCE);
    }
}

void kw_body(kf_paint *v,int id,kw_pose pose,int dir,int x,int feet,
             int height,int alpha,unsigned tint,int blend)
{
    kf_sprite(v,KC_ALT+id,(kf_pose)pose,dir,x,feet,height,alpha,tint,blend);
}

static void actor(kf_paint *v,const kw_match *m,int i)
{
    const kw_fighter *p=&m->p[i];
    view_pose pose=active_pose(m,i);
    screen_point a=project(v,p->pos);
    int dir=p->dir;
    int height=kw_human_height(p->id)*a.s/1000;
    int feet=a.y-p->z*a.s/1000;
    if (m->pair.kind==TOSS && m->pair.owner==i &&
        m->pair.age>m->pair.duration*2/3)
        dir=m->pair.end[i].x>m->pair.end[1-i].x?-1:1;
    if (m->pair.kind==COVER && m->pair.owner==i) feet-=height*13/100;
    if (v->motion && p->state==IDLE && m->pair.kind==SEPARATE) {
        height+=wave(m->tick+57u*(unsigned)i,3,51);
    }
    if (p->state==WHIPPED && p->velocity.x) dir=p->velocity.x>0?1:-1;
    if (p->state==SPRINT && p->velocity.x) dir=p->velocity.x>0?1:-1;
    if (m->pair.kind==CLINCH && v->motion) a.x+=wave(m->tick,2,131);
    if (p->pop==MAX_POP && kw_ready(p) && m->pair.kind==SEPARATE) {
        kf_glow(v,a.x,feet-height/2,height*2/3,kf_cast[p->id].color,91);
        if (v->motion) for (unsigned j=0;j<12;++j) {
            int x=(int)((j*37)%135)-67;
            int y=(int)((v->tick*2+j*29)%132);
            kf_slab(v,a.x+x,feet-y,2,6,1,SUN,205-y);
        }
    }
    int id=p->id+(pose.classic?0:KC_ALT);
    if (v->motion && (p->state==WHIPPED || p->state==SPRINT || (p->z>38 && m->pair.kind!=TOSS))) {
        kf_sprite(v,id,(kf_pose)pose.cell,dir,a.x-dir*22,feet+1,height,
                  91,team_colors[i],151);
    }
    int tint=m->p[0].id==m->p[1].id && i==1?71:0;
    bool flash=m->freeze>1 && (p->state==STAGGER || p->state==FALLING ||
                               p->state==DOWNED) && v->motion;
    kf_sprite(v,id,(kf_pose)pose.cell,dir,a.x,feet,height,255,
              flash?PEARL:team_colors[i],flash?130:tint);
}

static void referee(kf_paint *v,const kw_match *m)
{
    bool pin=m->pair.kind==COVER || m->pair.kind==SUBMISSION;
    if (!pin && m->phase!=INTRO && m->phase!=VERDICT) return;
    int dir=1,frame=0;
    screen_point p=at(v,0,-47);
    if (pin) {
        screen_point q=project(v,m->p[1-m->pair.owner].pos);
        dir=q.x<480?-1:1;
        p=q;
        p.x-=dir*158*p.s/1000;
        p.y-=8;
        int t=m->pair.age%COUNT_TICKS;
        frame=t>=45 || (m->pair.count>0 && t<11)?2:1;
        if (m->pair.kind==SUBMISSION) {
            p.x-=dir*40;
            frame=1;
        }
    } else if (m->phase==VERDICT) {
        if (m->winner<0) return;
        p=project(v,m->p[m->winner].pos);
        dir=p.x<480?-1:1;
        p.x-=dir*239;
        p.y-=18;
        frame=3;
    }
    int h=151*p.s/1000;
    if (pin && frame==1 && v->motion) h+=m->pair.age%COUNT_TICKS/4;
    oval(v,p.x,p.y,56,12,INK,87);
    kilix_asset_region image=kilix_asset_atlas_cell(v->art+KC_EXTRA,
        (unsigned)frame%2,(unsigned)frame/2);
    int width=304*h/208;
    kf_stamp(v,image,p.x-width/2,p.y-234*h/208,width,240*h/208,dir,255,0,0);
}

static void effect(kf_paint *v,const kw_particle *e)
{
    if (e->life<=e->age) return;
    screen_point pos=project(v,e->pos);
    int x=pos.x,y=pos.y-e->z*pos.s/1000;
    int t=e->age,a=255-t*255/e->life;
    if (!v->motion && e->kind!=IMPACT && e->kind!=FLASH) return;
    uint32_t state=e->seed;
    if (e->kind==RING_WAVE || e->kind==PUFF) {
        int r=e->kind==PUFF?21:69;
        for (int i=0;i<17;++i) {
            int z=(int)(kf_random(&state)%37u);
            int u=(r+z+t*3)*(i%2?1:-1);
            oval(v,x+u,y+z-19-t,6+t/3,5+t/3,i%2?e->color:PEARL,a/3);
        }
        return;
    }
    if (v->motion) kf_glow(v,x,y,58,e->color,a/2);
    for (int j=0;j<(v->motion?16:6);++j) {
        int u=(int)(kf_random(&state)%123u)-61;
        int w=(int)(kf_random(&state)%105u)-52;
        int start=t+2;
        int end=start+(e->kind==IMPACT?8:3);
        if (e->kind==GLINT) {
            kw_star(v,x+u,y+w-t*3,4+j%5,e->color,a);
        } else {
            kf_line(v,x+u*start/12,y+w*start/12,x+u*end/12,y+w*end/12,
                    2+j%4,j%3?e->color:IVORY,a);
        }
    }
    if (e->kind==IMPACT || e->kind==FLASH)
        kw_star(v,x,y,7+a/9,IVORY,a);
}

static int frame_lift(kf_paint *v,const kw_match *m)
{
    /* The two bodies in a press can stack taller than the space between
     * the far ropes and the timer. Track their upper silhouette together
     * so the palms remain under the lifted wrestler, even at the back. */
    int shift=0;
    for (int i=0;i<2;++i) {
        const kw_fighter *p=&m->p[i];
        if (!p->z && m->pair.kind!=TOSS) continue;
        screen_point a=project(v,p->pos);
        int h=kw_human_height(p->id);
        view_pose pose=active_pose(m,i);
        if (pose.classic) h=h*9/10;
        else if (pose.cell==ARCH) h=h*2/3;
        else if (pose.cell==SPLASH || pose.cell==BOOTS) h=h*3/5;
        else if (pose.cell==PERCH || pose.cell==CROUCHED) h=h*3/4;
        else if (pose.cell==HOIST) h=h*109/100;
        int needed=84-a.y+(p->z+h)*a.s/1000;
        if (needed>shift) shift=needed;
    }
    return kf_clamp(shift,0,m->pair.kind==TOSS?125:39);
}

void kw_ring(kf_paint *v,const kw_game *g)
{
    const kw_match *m=&g->match;
    v->dx=v->dy=0;
    if (v->motion && m->shake) {
        v->dx=wave(m->tick,m->shake/2,853);
        v->dy=wave(m->tick,m->shake/3,1257);
    }
    v->dy+=frame_lift(v,m);
    crowd(v,m);
    canvas(v,m);
    sr_canvas_set_clip(&v->canvas,0,0,KF_W,FLOOR_Y+EDGE+3);
    ropes(v,m,false);
    footprints(v,m,g->boxes && g->screen!=DEMO);
    referee(v,m);
    int last=m->p[1].pos.y>m->p[0].pos.y?1:0;
    if (m->pair.kind!=SEPARATE) {
        last=m->pair.owner;
        if (m->pair.kind==TOSS && m->pair.age<m->pair.duration*3/4 &&
            !(m->pair.move==FINISHER && wrestlers[m->p[last].id].style==FLYER))
            last=1-last;
    } else if (m->p[0].state==DOWNED || m->p[1].z>40) last=1;
    else if (m->p[1].state==DOWNED || m->p[0].z>40) last=0;
    actor(v,m,1-last);
    actor(v,m,last);
    for (int i=0;i<MAX_EFFECTS;++i) effect(v,&m->fx[i]);
    ropes(v,m,true);
    sr_canvas_reset_clip(&v->canvas);
    if (v->motion && m->flash) kf_box(v,0,0,KF_W,KF_H,PEARL,12*m->flash);
    if (m->phase==VERDICT && m->winner>=0 && !m->next_fall && v->motion)
        kw_confetti(v,(unsigned)m->phase_tick);
}
