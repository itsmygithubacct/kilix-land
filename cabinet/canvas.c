#include "canvas.h"

#include <stdio.h>
#include <string.h>

static const kc_theme fighter={
    "kilix-fighter",{"hearthmarket","nullmarket","emberlight","mapleloop",
                     "title","logo",NULL},576,NULL
};

static bool load_art(kf_paint *v,const kilix_asset_manifest *m,
                     const kilix_asset_locator *root,const kc_theme *theme,
                     const char *id,int i)
{
    const kilix_asset_manifest_atlas *entry=kilix_asset_manifest_find_atlas(m,id);
    char path[4096];
    const kilix_asset_image *im=NULL;
    kilix_asset_limits limit;
    kilix_asset_limits_init(&limit);
    unsigned grid=i<KF_COUNT || i>=KC_ALT?4u:i==KC_EXTRA?2u:1u;
    if (!entry || entry->columns!=grid || entry->rows!=grid ||
        kilix_asset_resolve(root,entry->path,path,sizeof path)!=KILIX_ASSET_OK ||
        kilix_asset_cache_load_png(&v->cache,path,&limit,&im)!=KILIX_ASSET_OK ||
        im->width!=entry->width || im->height!=entry->height ||
        !kilix_asset_atlas_init_grid(&v->art[i],im,grid,grid)) return false;
    if (grid>1) return im->width==304*grid && im->height==240*grid;
    if (i==KF_LOGO) return im->width>100 && im->height>50;
    if (i==KF_TITLE ? (im->width!=KF_W || im->height!=KF_H)
                     : (im->width!=1024 || im->height!=theme->scene_height)) return false;

    sr_canvas *c=&v->scene[i-KF_COUNT];
    if (!sr_canvas_init(c,(int)im->width,(int)im->height)) return false;
    for (int y=0;y<c->h;++y) {
        const uint8_t *row=im->pixels+(size_t)y*im->stride;
        for (int x=0;x<c->w;++x,row+=4)
            c->px[y*c->w+x]=0xff000000u | (unsigned)row[0]<<16 |
                           (unsigned)row[1]<<8 | row[2];
    }
    return true;
}

static bool load_bank(kf_paint *v,const char *root,const kc_theme *theme,
                      int first,bool cast_only)
{
    kilix_asset_locator locator;
    kilix_asset_locator_init(&locator);
    locator.source_root=root;
    kilix_asset_manifest m={0};
    char path[4096];
    int count=KF_ATLASES+(theme->scenes[KF_WORLDS+2]!=NULL);
    int expected=count+(theme->pose_prefix?KF_COUNT:0);
    bool ok=kilix_asset_resolve(&locator,"manifest.json",path,sizeof path)==KILIX_ASSET_OK &&
        kilix_asset_manifest_load_json(&m,path,512u*1024u)==KILIX_ASSET_OK &&
        m.game && !strcmp(m.game,theme->game) && m.atlas_count==(size_t)expected;
    for (int i=0;ok && i<(cast_only?KF_COUNT:count);++i) {
        const char *id=i<KF_COUNT?kf_cast[i].id:theme->scenes[i-KF_COUNT];
        ok=load_art(v,&m,&locator,theme,id,i<KF_COUNT?first+i:i);
        if (!ok) fprintf(stderr,"Cannot load %s under %s\n",id,root);
    }
    if (theme->pose_prefix && !cast_only) for (int i=0;ok && i<KF_COUNT;i++) {
        char id[96];
        int n=snprintf(id,sizeof id,"%s%s",theme->pose_prefix,kf_cast[i].id);
        ok=n>0 && (size_t)n<sizeof id && load_art(v,&m,&locator,theme,id,KC_ALT+i);
        if (!ok) fprintf(stderr,"Cannot load %s under %s\n",id,root);
    }
    kilix_asset_manifest_clear(&m);
    return ok;
}

bool kc_paint_init(kf_paint *v,const char *root,const kc_theme *theme,
                   const char *fighter_root)
{
    *v=(kf_paint){0};
    unsigned mb=fighter_root || theme->pose_prefix?256u:128u;
    bool ok=!(fighter_root && theme->pose_prefix) &&
        sr_canvas_init(&v->canvas,KF_W,KF_H) &&
        kilix_asset_cache_init(&v->cache,KC_MAX_ART,mb*1024*1024) &&
        (!fighter_root || load_bank(v,fighter_root,&fighter,0,true)) &&
        load_bank(v,root,theme,fighter_root?KC_ALT:0,false);
    if (!ok) { kf_paint_free(v); return false; }
    kf_text_init();
    return true;
}

bool kf_paint_init(kf_paint *v,const char *root)
{
    return kc_paint_init(v,root,&fighter,NULL);
}

void kf_paint_free(kf_paint *v)
{
    kilix_asset_cache_clear(&v->cache);
    sr_canvas_free(&v->canvas);
    sr_canvas_free(&v->layer);
    for (int i=0;i<=KF_WORLDS;++i) sr_canvas_free(&v->scene[i]);
    *v=(kf_paint){0};
}

void kf_scene(kf_paint *v,int scene,int x,int y)
{
    const sr_canvas *s=&v->scene[scene];
    sr_blit(&v->canvas,s,(KF_W-s->w)/2+x,(KF_H-s->h)/2+y);
}

/* The HUD and ring use thousands of short integer spans. Process the red
 * and blue pair, then alpha and green, with soft-raster's 8-bit weights.
 * Each product fits its 16-bit lane, even at full coverage. */
static inline void span(sr_canvas *c,int y,int64_t x0,int64_t x1,
                        uint32_t color,unsigned coverage)
{
    if (x0<c->clip_x0) x0=c->clip_x0;
    if (x1>c->clip_x1) x1=c->clip_x1;
    if (x0>=x1) return;
    uint32_t *row=c->px+(size_t)y*(size_t)c->w;
    uint32_t *p=row+x0,*end=row+x1;
    if (coverage==256) {
        while (p<end) *p++=color;
        return;
    }
    const unsigned mask=0x00ff00ffu,rest=256-coverage;
    const unsigned rb=(color&mask)*coverage,ag=((color>>8)&mask)*coverage;
    for (;p<end;++p) {
        unsigned d=*p;
        unsigned lo=(((d&mask)*rest+rb)>>8)&mask;
        unsigned hi=(((d>>8)&mask)*rest+ag)&0xff00ff00u;
        *p=lo|hi;
    }
}

void kf_slab(kf_paint *v,int x,int y,int w,int h,int slant,unsigned color,int alpha)
{
    sr_canvas *c=&v->canvas;
    if (w<=0 || h<=0 || alpha<=0 || y>=c->clip_y1) return;
    int top=y<c->clip_y0?c->clip_y0:y;
    int bottom=(int64_t)y+h>c->clip_y1?c->clip_y1:y+h;
    unsigned t=alpha>=255?256u:((unsigned)alpha*256u+127u)/255u;
    color|=0xff000000u;
    for (int j=top;j<bottom;++j) {
        int64_t a=x,b=(int64_t)x+w;
        if (slant) {
            /* Include pixel centers on either diagonal edge, just like
             * sr_fill_convex. Work in half pixels for exact ties. */
            int64_t den=2*(int64_t)h;
            int64_t n=(den-2*((int64_t)j-y)-1)*slant+h;
            int64_t shift=n/den-(n%den<0);
            a+=shift-(n%den==0);
            b+=shift;
        }
        span(c,j,a,b,color,t);
    }
}

void kf_box(kf_paint *v,int x,int y,int w,int h,unsigned color,int alpha)
{
    kf_slab(v,x,y,w,h,0,color,alpha);
}

void kf_disc(kf_paint *v,int x,int y,int r,unsigned c,int alpha)
{
    sr_fill_circle(&v->canvas,(float)x,(float)y,(float)r,c,(float)alpha/255.f);
}

void kf_line(kf_paint *v,int x,int y,int tx,int ty,int width,unsigned c,int alpha)
{
    sr_line(&v->canvas,(float)x,(float)y,(float)tx,(float)ty,
            (float)width,c,(float)alpha/255.f,0,0);
}

/* Frayed ends on a swash of paint. Keep the ink pattern fixed as the
 * selection moves so it never flickers across menu frames. */
void kf_stripe(kf_paint *v,int x,int y,int w,int h,unsigned c)
{
    if (w<=0 || h<=0) return;
    kf_slab(v,x,y+2,w,h-4,h/3,c,255);
    uint32_t n=137;
    for (int k=0;k<24;++k) {
        int dy=(int)(kf_random(&n)%(unsigned)h);
        int tail=(int)(kf_random(&n)%41u)-10;
        int start=(int)(kf_random(&n)%24u);
        kf_box(v,x+(h-dy)/3-start,y+dy,w+tail+start,1+(k%3),c,210);
    }
    /* Keep the original vertical-then-horizontal order independent of
     * the compiler's order of evaluation of function arguments. */
    for (int k=0;k<10;++k) {
        int dy=(int)(kf_random(&n)%(unsigned)h);
        int dx=(int)(kf_random(&n)%45u);
        kf_slab(v,x+w+13+dx,y+dy,k%6+1,k%3+1,2,c,180);
    }
}

void kf_glow(kf_paint *v,int x,int y,int r,unsigned c,int alpha)
{
    for(int i=10;i>=1;--i) kf_disc(v,x,y,r*i/10,c,alpha*(12-i)/49);
}

/* Composite directly from a borrowed kilix-assets region. Filtering uses
 * premultiplied color to prevent transparent edge pixels bleeding into
 * the outlines. No per-draw allocations or temporary mirrored sheets. */
static inline unsigned mix_channel(unsigned a,unsigned b,unsigned t)
{
    return (a*(256u-t)+b*t)>>8;
}

static inline unsigned mix_rgb(unsigned a,unsigned b,unsigned t)
{
    unsigned rb=(((a&0xff00ffu)*(256u-t)+(b&0xff00ffu)*t)>>8)&0xff00ffu;
    unsigned g=(((a&0x00ff00u)*(256u-t)+(b&0x00ff00u)*t)>>8)&0x00ff00u;
    return rb|g;
}

/* Remap the narrow red hue band, keeping the source highlights, seams
 * and shadows. Ramp to zero near skin and orange fur. Work on filtered
 * samples so a second copy of each RGBA atlas is unnecessary. */
static inline unsigned blue_ink(unsigned rgb)
{
    int r=(int)(rgb>>16),g=(int)((rgb>>8)&255u),b=(int)(rgb&255u);
    int spread=g>b?g-b:b-g;
    int chroma=r-(g>b?g:b);
    int amount=8*(chroma-4*spread);
    if (amount<=0) return rgb;
    unsigned cool=(unsigned)(b+chroma/15)<<16 |
                  (unsigned)(g+chroma*2/5)<<8 | (unsigned)r;
    return amount<256?mix_rgb(rgb,cool,(unsigned)amount):cool;
}

void kf_stamp(kf_paint *v,kilix_asset_region s,int x,int y,int w,int h,
              int dir,int alpha,unsigned tint,int blend)
{
    sr_canvas *c=&v->canvas;
    if (!s.pixels || !s.width || !s.height || w<=0 || h<=0 || alpha<=0) return;
    int x0=kf_clamp(x,c->clip_x0,c->clip_x1),x1=kf_clamp(x+w,c->clip_x0,c->clip_x1);
    int y0=kf_clamp(y,c->clip_y0,c->clip_y1),y1=kf_clamp(y+h,c->clip_y0,c->clip_y1);
    if (x0>=x1 || y0>=y1) return;
    int step_x=(int)s.width*65536/w,step_y=(int)s.height*65536/h;
    int max_x=((int)s.width-1)*256,max_y=((int)s.height-1)*256;
    int start=(x0-x)*step_x+step_x/2-32768;
    if (dir<0) { start=max_x*256-start; step_x=-step_x; }
    for (int j=y0;j<y1;++j) {
        int fy=kf_clamp(((j-y)*step_y+step_y/2-32768)/256,0,max_y);
        const uint8_t *row=s.pixels+(size_t)(fy>>8)*s.stride;
        const uint8_t *below=fy==max_y ? row : row+s.stride;
        uint32_t *dst=c->px+j*c->w+x0;
        unsigned b=(unsigned)fy&255u;
        int pos=start;
        for (int i=x0;i<x1;++i,++dst,pos+=step_x) {
            int fx=kf_clamp(pos/256,0,max_x);
            int col=(fx>>8)*4;
            const uint8_t *p=row+col,*r=below+col;
            const uint8_t *q=fx==max_x?p:p+4,*t=fx==max_x?r:r+4;
            if (!(p[3]|q[3]|r[3]|t[3])) continue;
            unsigned a=(unsigned)fx&255u;
            unsigned color,opacity;
            if ((p[3]&q[3]&r[3]&t[3])==255) {
                opacity=(unsigned)alpha;
                color=0;
                for (int k=0;k<3;++k) color=(color<<8)|
                    mix_channel(mix_channel(p[k],q[k],a),mix_channel(r[k],t[k],a),b);
            } else {
                unsigned wp=p[3]*(256-a)*(256-b),wq=q[3]*a*(256-b);
                unsigned wr=r[3]*(256-a)*b,wt=t[3]*a*b;
                unsigned sum=wp+wq+wr+wt;
                if (sum<65536u) continue;
                opacity=(sum>>16)*(unsigned)alpha/255;
                color=0;
                for (int k=0;k<3;++k)
                    color=(color<<8)|((p[k]*wp+q[k]*wq+r[k]*wr+t[k]*wt)/sum);
            }
            if (v->blue_ink) color=blue_ink(color);
            if (blend>0) color=mix_rgb(color,tint,(unsigned)blend);
            if (opacity<255) color=mix_rgb(*dst,color,opacity);
            *dst=0xff000000u|color;
        }
    }
}

void kf_sprite(kf_paint *v,int id,kf_pose pose,int dir,int x,int feet,
               int height,int alpha,unsigned tint,int blend)
{
    int w=304*height/208,h=240*height/208;
    kilix_asset_region s=kilix_asset_atlas_cell(v->art+id, (unsigned)pose%4,(unsigned)pose/4);
    kf_stamp(v,s,x-w/2,feet-234*height/208,w,h,dir,alpha,tint,blend);
}

void kf_avatar(kf_paint *v,int id,int x,int y,int size,int dir)
{
    static const int offset[KF_COUNT]={
        11,6,12,8,5, 9,5,9,5,5, 9,10,12,7,7, 8,7,6,6,9
    };
    int crop= id==3 || id==4 || id==11 || id==14 ? 135 : 111;
    kilix_asset_region s=kilix_asset_image_region(v->art[id].image,
        (unsigned)(152+offset[id]-crop/2),20,(unsigned)crop,(unsigned)crop);
    kf_stamp(v,s,x,y,size,size,dir,255,0,0);
}
