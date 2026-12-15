#include "canvas.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Keep the integer HUD paths pixel-compatible with game-kit's rasterizer.
 * Include partially transparent destinations and clips on all four sides. */
int main(void)
{
    enum { W=53, H=31 };
    kf_paint view={0};
    sr_canvas reference;
    uint32_t a[W*H],b[W*H],seed=307;
    sr_canvas_wrap(&view.canvas,a,W,H);
    sr_canvas_wrap(&reference,b,W,H);
    for (int k=0;k<4096;++k) {
        for (int i=0;i<W*H;++i) a[i]=b[i]=kf_random(&seed);
        int x=(int)(kf_random(&seed)%70u)-15;
        int y=(int)(kf_random(&seed)%43u)-11;
        int w=1+(int)(kf_random(&seed)%42u);
        int h=1+(int)(kf_random(&seed)%33u);
        int slant=k%4?(int)(kf_random(&seed)%61u)-30:0;
        unsigned color=kf_random(&seed)&0xffffffu;
        int alpha=k%256;
        int clip=k%7;
        sr_canvas_set_clip(&view.canvas,clip,clip,W-clip*2,H-clip*2);
        sr_canvas_set_clip(&reference,clip,clip,W-clip*2,H-clip*2);
        if (!slant) {
            kf_box(&view,x,y,w,h,color,alpha);
            sr_fill_rect(&reference,(float)x,(float)y,(float)w,(float)h,color,(float)alpha/255.f);
        } else {
            const float xs[]={(float)(x+slant),(float)(x+w+slant),(float)(x+w),(float)x};
            const float ys[]={(float)y,(float)y,(float)(y+h),(float)(y+h)};
            kf_slab(&view,x,y,w,h,slant,color,alpha);
            sr_fill_convex(&reference,xs,ys,4,color,(float)alpha/255.f);
        }
        assert(!memcmp(a,b,sizeof a));
    }
    puts("PASS 4096 clipped arcade spans against soft-raster");

    /* Put the stripe's right edge at zero. Its first fleck is a single
     * pixel centered at offset (50,6), outside the reach of the brush. */
    sr_canvas_reset_clip(&view.canvas);
    memset(a,0,sizeof a);
    kf_stripe(&view,-24,0,24,24,GOLD);
    assert(a[6*W+50] && !a[6*W+49] && !a[6*W+51]);
    puts("PASS fixed menu paint pattern");

    /* Team colors affect scarlet gloves. Fur, skin, highlights and fully
     * transparent pixels keep their original appearance on both sides. */
    const uint8_t ink[]={242,15,15,255, 244,119,19,255, 237,153,103,255,
                         254,254,253,255, 240,4,4,0};
    kilix_asset_region strip={.pixels=ink,.width=5,.height=1,.stride=20};
    memset(a,0,sizeof a);
    kf_stamp(&view,strip,0,0,5,1,1,255,0,0);
    view.blue_ink=true;
    kf_stamp(&view,strip,0,1,5,1,-1,255,0,0);
    assert((a[0]&0xffffffu)==0xf20f0fu && (a[W+4]&255u)==242);
    assert((a[W+4]>>16&255u)<40);
    for (int i=1;i<5;i++) assert(a[i]==a[W+4-i]);
    assert(!a[4] && !a[W]);
    puts("PASS optional blue ink, unmodified warm colors, mirroring and alpha");
    return 0;
}
