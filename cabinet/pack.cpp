// Authoring helper only. Builds the in-game straight-alpha grid from the
// original 4x4 ink sheet. Never needed to compile or play the games.
// c++ -std=c++17 -O2 cabinet/pack.cpp -lpng -o build/pack
#include <png.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <vector>

struct Image {
    int w=0,h=0;
    std::vector<unsigned char> data;
    explicit Image(const char* path) {
        png_image im{};
        im.version=PNG_IMAGE_VERSION;
        if (!png_image_begin_read_from_file(&im,path))
            throw std::runtime_error(im.message);
        im.format=PNG_FORMAT_RGBA;
        if (im.width>4096 || im.height>4096) {
            png_image_free(&im);
            throw std::runtime_error("oversize");
        }
        w=(int)im.width; h=(int)im.height;
        data.resize(w*h*4);
        if (!png_image_finish_read(&im,nullptr,data.data(),0,nullptr))
            throw std::runtime_error(im.message);
    }
    Image(int w_,int h_) : w(w_), h(h_),data(w*h*4) {}
    void write(const char* name) {
        png_image im{};
        im.version=PNG_IMAGE_VERSION;
        im.format=PNG_FORMAT_RGBA;
        im.width=w;
        im.height=h;
        if (!png_image_write_to_file(&im,name,0,data.data(),0,nullptr))
            throw std::runtime_error(im.message);
    }
};
struct Part {
    int id, x0, y0, x1, y1, size;
    void add(int x,int y) {
        x0=std::min(x,x0); y0=std::min(y,y0);
        x1=std::max(x,x1); y1=std::max(y,y1);
        ++size;
    }
};

static std::vector<Part> parts(const Image& image, std::vector<int>& label,int grid)
{
    int w=image.w,h=image.h;
    std::vector<Part> all;
    std::vector<int> queue;
    int group=0;
    /* Find solid connected silhouettes before considering soft fringes.
       Cutting at w/4 first would clip several extended gloves and boots. */
    for (int start=0; start<w*h; ++start) {
        if (label[start] || image.data[4*start+3]<100) continue;
        Part part{++group,w,h,0,0,0};
        queue.clear();
        queue.push_back(start);
        label[start]=group;
        for (size_t k=0; k<queue.size(); ++k) {
            int i=queue[k], x=i%w, y=i/w;
            part.add(x,y);
            for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx) {
                int j=i+dy*w+dx;
                if (x+dx<0 || x+dx>=w || y+dy<0 || y+dy>=h) continue;
                if (label[j] || image.data[4*j+3]<100) continue;
                queue.push_back(j);
                label[j]=group;
            }
        }
        if (part.size>1400) all.push_back(part);
    }
    std::sort(all.begin(),all.end(),[](Part a, Part b){return a.size>b.size;});
    if ((int)all.size()<grid*grid) throw std::runtime_error("missing or touching silhouettes");
    all.resize(grid*grid);
    std::sort(all.begin(),all.end(),[](Part a, Part b){return a.y0+a.y1<b.y0+b.y1;});
    for(int i=0;i<grid*grid;i+=grid)
        std::sort(all.begin()+i,all.begin()+i+grid,[](Part a,Part b){return a.x0<b.x0;});
    /* Recover antialiasing, assigning only pixels close to a real shape. */
    for (auto &p:all) {
        if (p.size < w*h/220) throw std::runtime_error("fragment");
        for(int y=std::max(0,p.y0-5);y<=std::min(h-1,p.y1+5);++y)
            for(int x=std::max(0,p.x0-5);x<=std::min(w-1,p.x1+5);++x) {
                int i=y*w+x;
                if (label[i] || image.data[4*i+3]<8) continue;
                for(int v=std::max(0,y-3);v<=std::min(h-1,y+3) && !label[i];++v)
                    for (int u=std::max(0,x-3);u<=std::min(w-1,x+3);++u)
                        if (label[v*w+u]==p.id && image.data[(v*w+u)*4+3]>=100) {
                            label[i]=p.id;
                            break;
                        }
            }
    }
    return all;
}

static void place(const Image& in,const std::vector<int>& labels,const Part& p,
                  int cell,Image& output,int grid,bool wrestling,bool boxing,bool motion)
{
    constexpr int cw=304, ch=240;
    // Anatomical root is close to the center of the feet in guard. The
    // outstretched hand/foot must not pull the body backward when attacking.
    static const double pivot[]={.52,.51,.52,.52,.50,.40,.38,.48,
                                 .52,.35,.37,.40,.51,.57,.50,.49};
    static const int heights[]={208,206,155,205,191,188,165,214,
                                203,198,146,156,167,190,92,210};
    static const double ring_pivot[]={.49,.48,.50,.45,.40,.51,.50,.48,
                                      .50,.50,.50,.50,.44,.49,.50,.50};
    static const int ring_height[]={208,208,182,169,182,166,225,140,
                                    124,146,98,132,123,160,139,226};
    // Boxing's short punches need a planted back foot. Reach the end
    // of the glove without shrinking a long cross into a crouching jab.
    static const double glove_pivot[]={.54,.54,.51,.53,.49,.41,.43,.50,
                                       .42,.46,.54,.53,.50,.54,.50,.50};
    static const int glove_height[]={208,204,155,203,190,190,166,223,
                                     156,195,189,194,158,195,94,224};
    static const double motion_pivot[]={.54,.55,.52,.54,.46,.42,.42,.54,
                                        .52,.52,.52,.50,.51,.54,.50,.50};
    static const int motion_height[]={211,203,183,161,203,213,211,195,
                                      207,182,172,148,173,193,224,222};
    static const int referee_height[]={225,161,101,206};
    double h=p.y1-p.y0+1.,w=p.x1-p.x0+1.;
    double scale=heights[cell]/h;
    if (cell==14) scale=213./w;
    if (wrestling) {
        scale=ring_height[cell]/h;
        if (cell>=8 && cell<=11) {
            static const int spans[]={255,220,215,208};
            scale=spans[cell-8]/w;
        }
    }
    if (boxing) scale=cell==14 ? 260./w : glove_height[cell]/h;
    if (motion) scale=motion_height[cell]/h;
    if (grid==2) {
        static const int gear_height[]={225,205,165,213};
        scale=(boxing?gear_height:referee_height)[cell]/h;
    }
    // Keep horizontal extents clear of adjacent cells, including after
    // the root is moved for a far-reaching pose.
    double pivot_x=w*(grid==2?.50:wrestling?ring_pivot[cell]:
                      motion?motion_pivot[cell]:boxing?glove_pivot[cell]:pivot[cell]);
    scale=std::min({scale,147./pivot_x,147./(w-pivot_x),228./h});
    for (int v=0;v<ch;v++) for (int u=0;u<cw;u++) {
        const double left=p.x0+pivot_x+(u-cw/2)/scale, right=left+1/scale;
        const double top=p.y1+1+(v-234)/scale, bottom=top+1/scale;
        if (right<p.x0-4 || left>p.x1+4 || bottom<p.y0-4 || top>p.y1+4) continue;
        double sum[4]={};
        for (int y=std::max(0,(int)std::floor(top)); y<std::min((double)in.h,bottom); ++y)
            for (int x=std::max(0,(int)std::floor(left)); x<std::min((double)in.w,right); ++x) {
                int i=y*in.w+x;
                if (labels[i]!=p.id) continue;
                double weight=(std::min(right,x+1.)-std::max(left,(double)x))*
                              (std::min(bottom,y+1.)-std::max(top,(double)y));
                double a=weight*in.data[i*4+3];
                for (int c=0;c<3;++c) sum[c]+=a*in.data[i*4+c];
                sum[3]+=a;
            }
        if (sum[3]*scale*scale<6.) continue;
        int dest=((v+cell/grid*ch)*output.w+u+cell%grid*cw)*4;
        for(int c=0;c<3;++c) output.data[dest+c]=(unsigned char)std::round(sum[c]/sum[3]);
        output.data[dest+3]=(unsigned char)std::round(sum[3]*scale*scale);
    }
}

int main(int argc,char **argv)
{
    bool ring=argc==4 && !std::strcmp(argv[3],"wrestling");
    bool boxing=argc==4 && !std::strcmp(argv[3],"boxing");
    bool ref=argc==4 && !std::strcmp(argv[3],"referee");
    bool kit=argc==4 && !std::strcmp(argv[3],"kit");
    bool motion=argc==4 && !std::strcmp(argv[3],"motion");
    if (argc!=3 && !ring && !ref && !boxing && !kit && !motion) {
        std::fprintf(stderr,"usage: pack SOURCE.png OUTPUT.png [wrestling|referee|boxing|kit|motion]\n");
        return 2;
    }
    try {
        int grid=ref||kit?2:4;
        Image in(argv[1]),out(grid*304,grid*240);
        std::vector<int> labels(in.w*in.h,0);
        auto frames=parts(in,labels,grid);
        for(int i=0;i<grid*grid;++i)
            place(in,labels,frames[i],i,out,grid,ring,boxing||kit,motion);
        out.write(argv[2]);
    } catch(const std::exception &e) {
        std::fprintf(stderr,"%s: %s\n",argv[1],e.what());
        return 1;
    }
    return 0;
}
