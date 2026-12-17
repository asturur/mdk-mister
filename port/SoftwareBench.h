#pragma once
// Headless CPU replay of a live MDK draw queue. The original software
// engine's BSP order isn't available here, so use the port's depth bands.
#include "engine/render/Bmp.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace Mdk::Engine::Render::Software {
struct Clip { Vector4 pos; Vector2 uv; };
struct Point { float x,y,z,q,u,v; };
struct Texture {
    const byte* pixels{};
    int w{},h{},stride{},channels{};
    uint palette[256]{};
    bool sky{};
    uint top{},bottom{};
};

inline uint multiply(uint a,uint b) {
    if (b==0xffffffffu) return a;
    uint c=0;
    for (int i=0;i<32;i+=8)
        c |= ((((a>>i)&255)*((b>>i)&255)+127)/255)<<i;
    return c;
}
inline uint pack(Vector4 c) {
    auto channel=[](float f){ return byte(std::clamp(f,0.f,1.f)*255.f+.5f); };
    return Vertex::Rgba(channel(c.X),channel(c.Y),channel(c.Z),channel(c.W));
}
inline uint blend(uint src,uint dst,bool add) {
    const unsigned alpha=src>>24;
    if (alpha==255 && !add) return src;
    unsigned c=0xff000000;
    for (int i=0;i<24;i+=8) {
        auto a=(src>>i)&255,b=(dst>>i)&255;
        c |= std::min(255u,(a*alpha+b*(add?255:255-alpha)+127)/255)<<i;
    }
    return c;
}

struct Raster {
    int w,h;
    std::vector<uint> colour;
    std::vector<float> depth;
    Texture tex;
    uint tint{};
    bool test{},write{},cull{},alpha{},add{};
    float offset{};
    int submitted{}, skipped{};
    Raster(int width,int height):w(width),h(height),colour(w*h),depth(w*h) {}

    static float distance(Vector4 a,int plane) {
        switch(plane) {
        case 0: return a.Z;
        case 1: return a.W-a.Z;
        case 2: return a.W+a.X;
        case 3: return a.W-a.X;
        case 4: return a.W+a.Y;
        default: return a.W-a.Y;
        }
    }

    Point screen(Clip a) const {
        float q=1.f/a.pos.W;
        return {(1+a.pos.X*q)*(.5f*w),(1-a.pos.Y*q)*(.5f*h),
                offset+.5f*a.pos.Z*q,q,a.uv.X*q*tex.w,a.uv.Y*q*tex.h};
    }

    // Fixed-point wrapping within one texture frame. Most world textures
    // have power-of-two dimensions. Preserve exact repeat for the others.
    static int wrap(int x,int n) {
        if ((n&(n-1))==0) return x & (n-1);
        if (unsigned(x)<unsigned(n)) return x;
        int r=x%n;
        return r<0 ? r+n : r;
    }
    uint sample(int u,int v) const {
        if (!tex.pixels) return tint;
        int x=wrap(u,tex.w);
        int index=wrap(v,tex.h)*tex.stride+x;
        uint c;
        if (tex.channels==1) c=tex.palette[tex.pixels[index]];
        else std::memcpy(&c,tex.pixels+index*4,4);
        return multiply(c,tint);
    }

    // Scanline edge intersections at pixel centers. Recompute perspective
    // at span boundaries, interpolate texture coordinates for up to 8 samples.
    void triangle(Point a,Point b,Point c) {
        float area=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
        if ((cull && area<=0) || std::abs(area)<1e-5f) return;
        if (a.y>b.y) std::swap(a,b);
        if (a.y>c.y) std::swap(a,c);
        if (b.y>c.y) std::swap(b,c);
        int start=std::max(0,int(std::ceil(a.y-.5f)));
        int end=std::min(h,int(std::ceil(c.y-.5f)));
        if (start>=end) return;
        auto slope=[](Point p,Point r) { return r.y==p.y ? 0.f : (r.x-p.x)/(r.y-p.y); };
        const float ac=slope(a,c), ab=slope(a,b), bc=slope(b,c);
        float inv=1.f/((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x));
        auto gradient=[&](float x,float y,float z) {
            return Vector2{((y-x)*(c.y-a.y)-(z-x)*(b.y-a.y))*inv,
                           ((z-x)*(b.x-a.x)-(y-x)*(c.x-a.x))*inv};
        };
        auto dz=gradient(a.z,b.z,c.z), dq=gradient(a.q,b.q,c.q);
        auto du=gradient(a.u,b.u,c.u), dv=gradient(a.v,b.v,c.v);
        for (int y=start;y<end;++y) {
            float dy=y+.5f-a.y;
            float left=a.x+dy*ac;
            float right=y+.5f<b.y ? a.x+dy*ab : b.x+(y+.5f-b.y)*bc;
            if (left>right) std::swap(left,right);
            int x=std::max(0,int(std::ceil(left-.5f)));
            int stop=std::min(w,int(std::ceil(right-.5f)));
            if (x>=stop) continue;
            float dx=x+.5f-a.x;
            float z=a.z+dx*dz.X+dy*dz.Y, q=a.q+dx*dq.X+dy*dq.Y;
            float u=a.u+dx*du.X+dy*du.Y, v=a.v+dx*dv.X+dy*dv.Y;
            // The sky grid is already in screen space, so there is no
            // perspective divide. Only sample it for untouched pixels.
            if (tex.sky) {
                int is=int(u*4096),it=int(v*4096),ds=int(du.X*4096),dt=int(dv.X*4096);
                for (int i=y*w+x; x<stop; ++i,++x,is+=ds,it+=dt) {
                    if (depth[i] <= 1.f) continue;
                    int row=it>>12;
                    colour[i]=row<=0 ? tex.top : row>=tex.h-1 ? tex.bottom :
                        tex.palette[tex.pixels[(row-1)*tex.stride+wrap(is>>12,tex.w)]];
                }
                continue;
            }
            // Common opaque, repeating world materials. One reciprocal
            // per eight pixels, with fixed point stepping inside each span.
            if (write && tex.pixels && tex.channels==1 && tint==Vertex::White &&
                (tex.w&(tex.w-1))==0 && (tex.h&(tex.h-1))==0) {
                int maskX=tex.w-1,maskY=tex.h-1;
                float r=4096.f/q;
                int is=int(u*r),it=int(v*r);
                while (x+8<stop) {
                    q+=8*dq.X; u+=8*du.X; v+=8*dv.X;
                    float next=4096.f/q;
                    int ns=int(u*next), nt=int(v*next);
                    int ds=(ns-is)>>3,dt=(nt-it)>>3;
                    for (int i=0;i<8;++i,is+=ds,it+=dt,z+=dz.X) {
                        int idx=y*w+x+i;
                        if (z>depth[idx]) continue;
                        int k=((it>>12)&maskY)*tex.stride+((is>>12)&maskX);
                        unsigned index=tex.pixels[k];
                        if (index) {
                            colour[idx]=tex.palette[index];
                            depth[idx]=z;
                        }
                    }
                    x+=8; is=ns; it=nt;
                }
            }
            while (x<stop) {
                int n=std::min(8,stop-x);
                float r=4096.f/q;
                float s=u*r,t=v*r;
                float last=4096.f/(q+(n-1)*dq.X);
                float scale=n>1 ? 1.f/(n-1) : 0.f;
                int is=int(s),it=int(t);
                int ds=int(((u+(n-1)*du.X)*last-s)*scale);
                int dt=int(((v+(n-1)*dv.X)*last-t)*scale);
                int idx=y*w+x;
                for (int i=0;i<n;++i,++idx,z+=dz.X,is+=ds,it+=dt) {
                    if (test && z>depth[idx]) continue;
                    uint pixel=sample(is>>12,it>>12);
                    if (!(pixel>>24)) continue;
                    colour[idx]=alpha ? blend(pixel,colour[idx],add) : pixel;
                    if (write) depth[idx]=z;
                }
                x+=n; u+=n*du.X; v+=n*dv.X; q+=n*dq.X;
            }
        }
    }

    void draw(const Vertex* vertices,int count,const Matrix4x4& m,uint material) {
        submitted+=count/3;
        for (int i=0;i+2<count;i+=3) {
            Clip buf[2][12];
            Clip *in=buf[0], *out=buf[1];
            for (int j=0;j<3;++j) {
                const auto& v=vertices[i+j];
                in[j]={Vector4::Transform(v.Position,m),v.Uv};
            }
            int n=3;
            for (int plane=0;plane<6 && n>=3;++plane) {
                int k=0;
                auto prev=in[n-1];
                float d0=distance(prev.pos,plane);
                for (int j=0;j<n;++j) {
                    auto p=in[j];
                    float d1=distance(p.pos,plane);
                    if ((d0>=0)!=(d1>=0)) {
                        float f=d0/(d0-d1);
                        out[k++]={prev.pos+(p.pos-prev.pos)*f,prev.uv+(p.uv-prev.uv)*f};
                    }
                    if (d1>=0) out[k++]=p;
                    prev=p; d0=d1;
                }
                n=k;
                std::swap(in,out);
            }
            if (n<3) continue;
            // Flat tint approximates the handful of Gouraud triangles.
            tint=multiply(vertices[i].Colour,material);
            auto first=screen(in[0]),prev=screen(in[1]);
            for (int j=2;j<n;++j) {
                auto p=screen(in[j]);
                triangle(first,prev,p);
                prev=p;
            }
        }
    }

    void frame(const View& view,Vector4 clear,const auto& scene,const auto& buffers,
               const auto& images,const Panorama* sky,const auto& grid) {
        submitted=skipped=0;
        std::fill(colour.begin(),colour.end(),pack(clear));
        std::fill(depth.begin(),depth.end(),2.f);
        for (Pass pass:{Pass::Solid,Pass::DoubleSided,Pass::Mirror,Pass::Blended,Pass::OnTop,Pass::Overlay}) {
            // Fill the sky only where opaque geometry left the far plane visible.
            if (pass==Pass::Blended && sky) {
                const auto& img=images.at(sky->Sky);
                tex={img.pixels.data(),int(sky->WrapWidth),img.height+2,img.width,1};
                tex.sky=true;
                std::memcpy(tex.palette,images.at(sky->Palette).pixels.data(),1024);
                for (auto& c:tex.palette) c|=0xff000000;
                tex.top=tex.palette[sky->TopColour]; tex.bottom=tex.palette[sky->BottomColour];
                test=true; write=cull=alpha=false;
                offset=0;
                draw(grid.data(),int(grid.size()),Matrix4x4::Identity(),Vertex::White);
            }
            cull=pass==Pass::Solid;
            alpha=pass==Pass::Overlay || pass==Pass::Blended;
            test=pass!=Pass::Overlay && pass!=Pass::OnTop;
            write=test && !alpha;
            for (const auto& d:scene) {
                const auto& mat=d.material;
                if (mat.Pass!=pass || !d.count) continue;
                if (pass==Pass::Mirror || d.primitive!=Primitive::Triangles) { ++skipped; continue; }
                add=mat.Blend==Blend::Add;
                offset=DepthBands::Of(d.band).Min;
                tex.pixels=nullptr; tex.w=tex.h=1;
                if (mat.Texture!=Material::None) {
                    const auto& img=images.at(mat.Texture);
                    int height=img.height/std::max(1,mat.FrameCount);
                    if (d.frame<0 || d.frame>=std::max(1,mat.FrameCount)) throw ArgumentException("Bad texture frame");
                    tex={img.pixels.data()+size_t(d.frame)*height*img.width*img.channels,
                         img.width,height,img.width,img.channels};
                    if (tex.channels==1) {
                        std::memcpy(tex.palette,images.at(mat.Palette).pixels.data(),1024);
                        tex.palette[0]=0;
                        for (int i=1;i<256;++i) tex.palette[i]|=0xff000000;
                    }
                }
                auto m=d.world;
                if (pass!=Pass::Overlay) {
                    if (mat.DepthLayer) m=m*DepthPull::Of(view.Position,d.primitive,mat.DepthLayer);
                    m=m*view.ViewProjection;
                }
                const auto& mesh=buffers.at(d.mesh);
                if (d.first<0 || d.count<0 || size_t(d.first)+d.count>mesh.size())
                    throw ArgumentException("CPU mesh draw out of bounds");
                draw(mesh.data()+d.first,d.count,m,pack(mat.Colour));
            }
        }
    }
};

inline void measure(const View& camera,Vector4 clear,const auto& scene,const auto& buffers,
                    const auto& images,const Panorama* sky,const auto& grid,size_t insets,const std::string& path) {
    using Clock=std::chrono::steady_clock;
    for (auto [w,h]:{std::pair{640,480},{600,360},{320,240}}) {
        Raster r(w,h);
        std::array<double,25> times;
        for (int i=-3;i<int(times.size());++i) {
            auto start=Clock::now();
            r.frame(camera,clear,scene,buffers,images,sky,grid);
            auto end=Clock::now();
            if (i>=0) times[i]=std::chrono::duration<double,std::milli>(end-start).count();
        }
        std::sort(times.begin(),times.end());
        uint checksum=0;
        for (auto c:r.colour) checksum=31*checksum+c;
        std::printf("CPU %dx%d triangles=%d omittedDraws=%d insets=%zu p50=%.3fms p95=%.3fms checksum=%08x\n",
                    w,h,r.submitted,r.skipped,insets,times[12],times[23],checksum);
        if (w==640) Bmp::Write(path,w,h,{reinterpret_cast<const byte*>(r.colour.data()),r.colour.size()*4});
    }
}
}
