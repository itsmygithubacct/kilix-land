#ifndef KILIX_WRESTLING_DRAW_H
#define KILIX_WRESTLING_DRAW_H

#include "canvas.h"
#include "tour.h"

enum { PEARL=0xf8fcff, SUN=0xffdf55, SKY=0x80ecff, NAVY=0x111c3e, MINT=0x65ff9b };

bool kw_paint_init(kf_paint *v,const char *root,const char *fighter_root);
void kw_draw(kf_paint *v,const kw_game *g);
void kw_ring(kf_paint *v,const kw_game *g);
void kw_menus(kf_paint *v,const kw_game *g);
void kw_logo(kf_paint *v,int x,int y,int width);
void kw_star(kf_paint *v,int x,int y,int radius,unsigned color,int alpha);
void kw_body(kf_paint *v,int id,kw_pose pose,int dir,int x,int feet,
             int height,int alpha,unsigned tint,int blend);
void kw_fit(kf_paint *v,int align,int x,int y,int height,int max_width,
            unsigned color,const char *label);
void kw_sheen(kf_paint *v,int x,int y,int w,int h,unsigned color);
void kw_confetti(kf_paint *v,unsigned time);
const char *kw_side(const kw_game *g,int side);
bool kw_headless(kf_paint *v,int ticks);
bool kw_preview(kf_paint *v,const char *directory);

#endif
