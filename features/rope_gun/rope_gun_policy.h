#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rope_gun {
struct Vec { double x=0,y=0,z=0; };
inline Vec operator+(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec operator-(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec operator*(Vec a,double s){return {a.x*s,a.y*s,a.z*s};}
inline double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline double norm(Vec v){return std::sqrt(dot(v,v));}
inline bool finite(Vec v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
inline bool coordinate(Vec v){return finite(v)&&std::fabs(v.x)<=30000&&std::fabs(v.y)<=30000&&std::fabs(v.z)<=30000;}
constexpr double MinLength=0.25,MaxLength=200,RayRange=500,PointTolerance=0.25,SelectTolerance=0.4;
constexpr std::uint32_t ResourceTimeout=2000;
constexpr int RopeType=4,MaxVertices=64,MaxRopes=64;
enum Action { Tighten,Loosen,Scope,Select,Self,DeleteSelected,DeleteLatest,DeleteAll,ActionCount };
struct Edge {
    bool armed=false;
    bool sample(bool down,bool reset){if(reset){armed=false;return false;}if(!down){armed=true;return false;}bool result=armed;armed=false;return result;}
};
inline double frameStep(double dt){return std::isfinite(dt)&&dt>0 ? (std::min)(dt,0.05) : 0;}
inline double adjust(double length,double speed,double dt,int direction){return std::clamp(length+speed*frameStep(dt)*direction,MinLength,MaxLength);}
struct Force { Vec a{},b{};double magnitude=0; };
inline Force tension(Vec pa,Vec pb,Vec va,Vec vb,double length,double k,double c,double cap){
    if(!coordinate(pa)||!coordinate(pb)||!finite(va)||!finite(vb)||!std::isfinite(length)||!std::isfinite(k)||
       !std::isfinite(c)||!std::isfinite(cap)||length<MinLength||k<0||c<0||cap<=0)return {};
    Vec delta=pb-pa;double d=norm(delta);
    if(!std::isfinite(d)||d<=length||d<1e-6)return {};
    Vec u=delta*(1/d);double raw=k*(d-length)+c*dot(vb-va,u);
    if(!std::isfinite(raw))return {};
    double t=std::clamp(raw,0.0,cap);return {u*t,u*(-t),t};
}
inline double budget(double total,double cap){return std::isfinite(total)&&std::isfinite(cap)&&total>0&&cap>0 ? (std::min)(1.0,cap/total) : 0;}
struct Near { double depth=0,distance=0; };
// Closest points between the finite sight segment and one real rope segment.
inline Near raySegment(Vec origin,Vec direction,double range,Vec a,Vec b){
    Vec u=direction*range,v=b-a,w=origin-a;
    double aa=dot(u,u),bb=dot(u,v),cc=dot(v,v),dd=dot(u,w),ee=dot(v,w);
    if(aa<1e-12)return {0,1e30};
    double s=0,t=0,den=aa*cc-bb*bb;
    if(cc<1e-12)s=std::clamp(-dd/aa,0.0,1.0);
    else {
        if(den>1e-12)s=std::clamp((bb*ee-cc*dd)/den,0.0,1.0);
        t=(bb*s+ee)/cc;
        if(t<0){t=0;s=std::clamp(-dd/aa,0.0,1.0);}
        else if(t>1){t=1;s=std::clamp((bb-dd)/aa,0.0,1.0);}
    }
    return {s*range,norm(w+u*s-v*t)};
}
}
