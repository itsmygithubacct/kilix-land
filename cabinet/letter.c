#include "canvas.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* The cabinet alphabet. Each pair is one vertex on a 14-unit cap grid,
 * semicolons separate contours. Even-odd fill cuts out the counters.
 * An area table keeps small type smooth without a font dependency. */
static const char *const letters[128]={
    ['A']="20709e6e6b3b3e0e;43386853",
    ['B']="0070929567989c7e0e;33636636;38686b3b",
    ['C']="207092955553333b5b59999c7e2e0c02",
    ['D']="0060939b6e0e;3353646a5b3b",
    ['E']="00909333358588383b9b9e0e",
    ['F']="00909333368689393e0e",
    ['G']="207092956563333b6b694946969c7e2e0c02",
    ['H']="0030356560909e6e68383e0e",
    ['I']="00303e0e",
    ['J']="3060909c7e2e0c08383b6b6333",
    ['K']="0030356090579e6e483a3e0e",
    ['L']="00303b8b8e0e",
    ['M']="00305770a0ae7e775b373e0e",
    ['N']="00306760909e6e373e0e",
    ['O']="2070929c7e2e0c02;33636b3b",
    ['P']="0070929779393e0e;33636636",
    ['Q']="2070929c8dae6e5d2d0b02;336369584a3a",
    ['R']="00709297799e6e49393e0e;33636636",
    ['S']="207092956563333577979c7e2e0c09393b6b69270502",
    ['T']="009093636e3e3303",
    ['U']="00303b6b60909c7e2e0c",
    ['V']="00304a60907e2e",
    ['W']="003037537770a09e6e594e1e",
    ['X']="0030466090679e6e493e0e36",
    ['Y']="0030456090686e3e3808",
    ['Z']="0090933b9b9e0e0b6303",
    ['0']="2070929c7e2e0c02;33636b3b",
    ['1']="20606e3e340402",
    ['2']="2070929669393b9b9e0e0826656333350502",
    ['3']="0070929577989c7e0e0b6b682825656303",
    ['4']="20503868649098a8ab9b9e6e6b0b08",
    ['5']="009093333577999c7e0e0b6b6808",
    ['6']="209093333577999c7e2e0c02;38686b3b",
    ['7']="0090935e2e6303",
    ['8']="2070929577989c7e2e0c08270502;33636535;38686b3b",
    ['9']="2070929c7e0e0b6b69290702;33636636",
    ['!']="00303909;0b3b3e0e",
    ['?']="20709296696a3a37656333350502;3b6b6e3e",
    ['+']="3161659598686c3c38080535",
    ['-']="05757808",
    ['.']="0b3b3e0e",
    [':']="03333606;0a3a3d0d",
    ['/']="40703e0e",
    ['<']="6090379e6e07",
    ['>']="0030973e0e57",
    ['\'']="0030331505",
    [',']="0b3b3d1e0e",
    ['%']="00202303;60903e0e;6b9b9e6e"
};

enum { EM=112, STRIDE=EM+1 };
static uint16_t area[128][STRIDE*STRIDE];
static int widths[128];

static int digit(char c)
{
    return (c>='a'?10+c-'a':c-'0')*8;
}

void kf_text_init(void)
{
    if (widths[' ']) return;
    widths[' ']=32;
    for (int c=0;c<128;++c) {
        const char *s=letters[c];
        if (!s) continue;
        int xx[48],yy[48],next[48],n=0,first=0;
        while (*s) {
            if (*s==';') { ++s; next[n-1]=first; first=n; continue; }
            assert(n<48 && s[1] && s[1]!=';');
            xx[n]=digit(*s++);
            yy[n]=digit(*s++);
            assert(xx[n]>=0 && xx[n]<=EM && yy[n]>=0 && yy[n]<=EM);
            if (xx[n]>widths[c]) widths[c]=xx[n];
            next[n]=n+1;
            ++n;
        }
        next[n-1]=first;
        for (int y=0;y<EM;++y) {
            int spans[EM+1]={0};
            for (int k=0;k<n;++k) {
                int j=next[k];
                if ((yy[k]>y)==(yy[j]>y)) continue;
                int x=xx[k]+(2*y+1-2*yy[k])*(xx[j]-xx[k])/(2*(yy[j]-yy[k]));
                spans[x]^=1;
            }
            unsigned count=0,in=0;
            for (int x=0;x<EM;++x) {
                in^=(unsigned)spans[x];
                count+=in;
                int i=y*STRIDE+x+1;
                area[c][i+STRIDE]=(uint16_t)(count+area[c][i]);
            }
        }
    }
}

static int letter(char ch)
{
    int c=(unsigned char)ch;
    if (c>='a' && c<='z') c-='a'-'A';
    return c<128 && widths[c] ? c : ' ';
}

static int advance(int c,int height)
{
    return ((widths[c]+12)*height+EM/2)/EM;
}

int kf_width(int height,const char *s)
{
    int w=0;
    for (;*s;++s) w+=advance(letter(*s),height);
    return w;
}

int kc_fit(int height,int max_width,const char *s)
{
    while (height>1 && kf_width(height,s)+height/6>max_width) --height;
    return height;
}

static int align_x(int align,int x,int width)
{
    if (align==CENTER) x-=width/2;
    if (align==ALIGN_RIGHT) x-=width;
    return x;
}

void kf_type(kf_paint *v,int align,int x,int y,int height,unsigned color,
             const char *s)
{
    if (height<1 || height>EM) return;
    x=align_x(align,x,kf_width(height,s));
    for (;*s;++s) {
        int c=letter(*s);
        int wide=(widths[c]*height+EM/2)/EM;
        if (c!=' ') for(int j=0;j<height;++j) {
            int y0=j*EM/height*STRIDE, y1=(j+1)*EM/height*STRIDE;
            int left=x+(height-j)/6;
            const uint16_t *t=area[c];
            for (int i=0;i<wide;++i) {
                int x0=i*EM/height,x1=(i+1)*EM/height;
                int cover=t[y1+x1]-t[y1+x0]-t[y0+x1]+t[y0+x0];
                if (!cover) continue;
                int samples=(y1-y0)/STRIDE*(x1-x0);
                if (samples==cover) sr_px(&v->canvas,left+i,y+j,color);
                else sr_blend(&v->canvas,left+i,y+j,color,(float)cover/(float)samples);
            }
        }
        x+=advance(c,height);
    }
}

void kf_head(kf_paint *v,int align,int x,int y,int height,unsigned color,
             const char *s)
{
    int d=height/16+1;
    kf_type(v,align,x+d,y+d+1,height,INK,s);
    kf_type(v,align,x,y,height,color,s);
}

void kf_caption(kf_paint *v,int align,int x,int y,unsigned color,const char *s)
{
    x=align_x(align,x,sr_text_width(s,1));
    sr_text_shadow(&v->canvas,(float)x,(float)y,s,color,1.f,1);
}

void kf_number(char *dst,size_t size,int value)
{
    (void)snprintf(dst,size,"%d",value);
}
