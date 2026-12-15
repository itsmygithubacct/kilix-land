#ifndef KILIX_CANVAS_H
#define KILIX_CANVAS_H

#include "cast.h"
#include "kilix_assets.h"
#include "soft_raster.h"

enum { KF_ATLASES=KF_COUNT+KF_WORLDS+2, KF_TITLE=KF_COUNT+KF_WORLDS,
       KF_LOGO=KF_TITLE+1, KC_EXTRA=KF_ATLASES, KC_ALT=KC_EXTRA+1,
       KC_MAX_ART=KC_ALT+KF_COUNT, P1=0xff5632, P2=0x3fe9fb, GOLD=0xffc534,
       INK=0x080d1c, IVORY=0xfff8e4, MUTED=0xaec3d8,
       ALIGN_LEFT=0, CENTER=1, ALIGN_RIGHT=2 };

typedef struct kf_paint {
    sr_canvas canvas;
    kilix_asset_cache cache;
    kilix_asset_atlas art[KC_MAX_ART];
    sr_canvas scene[KF_WORLDS+1];
    /* Optional, game-owned backdrop cache. Zero means unpainted. */
    sr_canvas layer;
    int layer_key;
    unsigned tick;
    int dx,dy;
    bool motion;
    /* Optional second-team ink for sprite sheets with scarlet accents. */
    bool blue_ink;
} kf_paint;

/* A second set of poses may use a prefix in the game's own bank or
 * extend the original Fighter cast with game-specific sheets. */
typedef struct kc_theme {
    const char *game;
    const char *scenes[KF_WORLDS+3];
    unsigned scene_height;
    const char *pose_prefix;
} kc_theme;

bool kc_paint_init(kf_paint *v,const char *root,const kc_theme *theme,
                   const char *fighter_root);
bool kf_paint_init(kf_paint *v,const char *root);
void kf_paint_free(kf_paint *v);
void kf_scene(kf_paint *v,int scene,int x,int y);
void kf_box(kf_paint *v,int x,int y,int w,int h,unsigned color,int alpha);
void kf_slab(kf_paint *v,int x,int y,int w,int h,int slant,unsigned color,int alpha);
void kf_stripe(kf_paint *v,int x,int y,int w,int h,unsigned color);
void kf_disc(kf_paint *v,int x,int y,int radius,unsigned color,int alpha);
void kf_line(kf_paint *v,int x,int y,int tx,int ty,int width,unsigned color,int alpha);
void kf_glow(kf_paint *v,int x,int y,int radius,unsigned color,int alpha);
void kf_stamp(kf_paint *v,kilix_asset_region src,int x,int y,int w,int h,
              int direction,int alpha,unsigned tint,int blend);
void kf_sprite(kf_paint *v,int id,kf_pose pose,int dir,int x,int feet,
               int height,int alpha,unsigned tint,int blend);
void kf_avatar(kf_paint *v,int id,int x,int y,int size,int direction);
void kf_caption(kf_paint *v,int align,int x,int y,unsigned color,const char *text);
void kf_type(kf_paint *v,int align,int x,int y,int height,unsigned color,
             const char *text);
void kf_head(kf_paint *v,int align,int x,int y,int height,unsigned color,
             const char *text);
int kf_width(int height,const char *text);
int kc_fit(int height,int max_width,const char *text);
void kf_number(char *dst,size_t size,int value);
void kf_text_init(void);

#endif
