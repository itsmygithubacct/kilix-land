#ifndef KILIX_BOXING_DRAW_H
#define KILIX_BOXING_DRAW_H

#include "canvas.h"
#include "game.h"

enum { RED=0xff3945, BLUE=0x30d6ff, BRASS=0xffc84b, PAPER=0xfff3d5,
       DEEP=0x070e20, NAVY=0x132343, DIM=0x94afca, MINT=0x64ffbf };
enum { SANDBAG, PEAR, BELT, BELL };
typedef struct kb_point { int x,y; } kb_point;
kb_point kb_glove(const kf_paint *v,int id,kb_action pose,int h);

bool kb_paint_init(kf_paint *v,const char *root);
void kb_draw(kf_paint *v,const kb_game *g);
void kb_menu(kf_paint *v,const kb_game *g);
void kb_drill_screen(kf_paint *v,const kb_game *g);
void kb_button_draw(kf_paint *v,const kb_game *g,int i,const char *name,const char *value);
void kb_sprite(kf_paint *v,int id,kb_action frame,int side,int x,int y,int h,int flash);
void kb_face(kf_paint *v,int id,int side,int x,int y,int size);
void kb_object(kf_paint *v,int id,int x,int base,int height);
void kb_shadow(kf_paint *v,int x,int y,int rx);
void kb_star(kf_paint *v,int x,int y,int r,unsigned color);
void kb_lane(kf_paint *v,int x,int y,int w,int cursor,int span,int early,int late,bool pressed);
void kb_bar(kf_paint *v,int x,int y,int w,int h,int value,int limit,unsigned color,bool reverse);
void kb_label(kf_paint *v,int align,int x,int y,int height,int width,unsigned color,const char *s);
void kb_particles(kf_paint *v,int x,int y,int age,int force,int dir,unsigned color);
void kb_footer(kf_paint *v,const char *left,const char *right);
bool kb_preview(kf_paint *v,const char *directory);
bool kb_headless(kf_paint *v,int ticks);

#endif
