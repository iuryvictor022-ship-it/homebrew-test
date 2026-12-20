#include "voxel/renderer.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>

namespace voxel {
namespace {
struct V { float x, y, z; };
V sub(V a, V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
float dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
V cross(V a, V b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
V norm(V a) {
    const float m=std::sqrt(dot(a,a));
    return m>0.00001f ? V{a.x/m,a.y/m,a.z/m} : V{0,0,1};
}
Color block_color(unsigned char type, float light) {
    Color base = type==2 ? Color{91,166,75} :
                 type==1 ? Color{130,86,54} : Color{112,116,122};
    return {
        static_cast<unsigned char>(base.r*light),
        static_cast<unsigned char>(base.g*light),
        static_cast<unsigned char>(base.b*light)
    };
}
}

SoftwareRenderer::SoftwareRenderer(int width, int height)
    : width_(width), height_(height),
      pixels_(static_cast<std::size_t>(width*height)),
      depth_(static_cast<std::size_t>(width*height),
             std::numeric_limits<float>::infinity()) {}

void SoftwareRenderer::render(const Mesh& mesh, const Player& camera) {
    const Color sky{105,165,218};
    std::fill(pixels_.begin(),pixels_.end(),sky);
    std::fill(depth_.begin(),depth_.end(),
              std::numeric_limits<float>::infinity());

    const Vec3 f=camera.forward();
    const V forward=norm({f.x,f.y,f.z});
    const V right=norm(cross({0,1,0},forward));
    const V up=norm(cross(forward,right));
    const V eye{camera.position.x,camera.position.y,camera.position.z};
    const float focal=static_cast<float>(height_)*0.9f;
    const float near_plane=0.08f;

    struct Screen { float x,y,z; };
    for(std::size_t i=0;i+2<mesh.vertices.size();i+=3) {
        Screen p[3];
        bool valid=true;
        for(int k=0;k<3;++k) {
            const Vertex& v=mesh.vertices[i+static_cast<std::size_t>(k)];
            const V rel=sub({v.x,v.y,v.z},eye);
            const float z=dot(rel,forward);
            if(z<=near_plane) { valid=false; break; }
            p[k]={width_*0.5f+dot(rel,right)*focal/z,
                  height_*0.5f-dot(rel,up)*focal/z,z};
        }
        if(!valid) continue;

        const float area=(p[1].x-p[0].x)*(p[2].y-p[0].y)-
                         (p[1].y-p[0].y)*(p[2].x-p[0].x);
        if(std::abs(area)<0.0001f) continue;
        const int minx=std::max(0,static_cast<int>(std::floor(
            std::min({p[0].x,p[1].x,p[2].x}))));
        const int maxx=std::min(width_-1,static_cast<int>(std::ceil(
            std::max({p[0].x,p[1].x,p[2].x}))));
        const int miny=std::max(0,static_cast<int>(std::floor(
            std::min({p[0].y,p[1].y,p[2].y}))));
        const int maxy=std::min(height_-1,static_cast<int>(std::ceil(
            std::max({p[0].y,p[1].y,p[2].y}))));
        const Vertex& v=mesh.vertices[i];
        const V normal=norm({v.nx,v.ny,v.nz});
        const float light=std::clamp(0.48f+0.52f*std::max(0.0f,
            dot(normal,norm({-0.4f,0.8f,-0.3f}))),0.25f,1.0f);
        const Color color=block_color(v.block_type,light);

        for(int y=miny;y<=maxy;++y) for(int x=minx;x<=maxx;++x) {
            const float px=x+0.5f, py=y+0.5f;
            const float a=((p[1].x-px)*(p[2].y-py)-
                           (p[1].y-py)*(p[2].x-px))/area;
            const float b=((p[2].x-px)*(p[0].y-py)-
                           (p[2].y-py)*(p[0].x-px))/area;
            const float c=1.0f-a-b;
            if(a<0 || b<0 || c<0) continue;
            const float z=1.0f/(a/p[0].z+b/p[1].z+c/p[2].z);
            const std::size_t index=static_cast<std::size_t>(y*width_+x);
            if(z<depth_[index]) { depth_[index]=z; pixels_[index]=color; }
        }
    }
}

bool SoftwareRenderer::save_ppm(const std::string& path) const {
    std::ofstream out(path,std::ios::binary);
    if(!out) return false;
    out<<"P6\n"<<width_<<" "<<height_<<"\n255\n";
    for(const Color& c:pixels_) {
        const char rgb[3]={static_cast<char>(c.r),static_cast<char>(c.g),
                           static_cast<char>(c.b)};
        out.write(rgb,3);
    }
    return static_cast<bool>(out);
}

} // namespace voxel
