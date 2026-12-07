#pragma once
#include <algorithm>
#include <cmath>
#include <limits>

// Standalone geometry; no GTA bindings. Parameters retain world-ray metres
// after transforming BOTH origin and direction (do not renormalize locally).
namespace vehicle_teleport_geometry {
struct Vec3 {double x=0,y=0,z=0;};
struct Bounds {Vec3 lo,hi;};
struct Ray {Vec3 origin,direction;double limit=2000;};
struct Interval {double enter=0,exit=0;};
inline Vec3 operator+(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec3 operator-(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec3 operator*(Vec3 a,double s){return {a.x*s,a.y*s,a.z*s};}
inline double dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline bool finite(Vec3 a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
inline bool valid(Bounds b){return finite(b.lo)&&finite(b.hi)&&b.hi.x>b.lo.x&&b.hi.y>b.lo.y&&b.hi.z>b.lo.z;}
inline bool valid(Ray r){return finite(r.origin)&&finite(r.direction)&&dot(r.direction,r.direction)>0 && std::isfinite(r.limit)&&r.limit>=0;}
inline bool intersect(Ray ray,Bounds box,Interval& hit){
    if(!valid(ray)||!valid(box))return false;
    double enter=0,exit=ray.limit;
    const double o[]={ray.origin.x,ray.origin.y,ray.origin.z},d[]={ray.direction.x,ray.direction.y,ray.direction.z};
    const double lo[]={box.lo.x,box.lo.y,box.lo.z},hi[]={box.hi.x,box.hi.y,box.hi.z};
    for(int axis=0;axis<3;++axis){
        if(d[axis]==0){if(o[axis]<lo[axis]||o[axis]>hi[axis])return false;continue;}
        double nearT=(lo[axis]-o[axis])/d[axis],farT=(hi[axis]-o[axis])/d[axis];
        if(nearT>farT)std::swap(nearT,farT);
        enter=(std::max)(enter,nearT);exit=(std::min)(exit,farT);
        if(enter>exit)return false;
    }
    hit={enter,exit};return true;
}
inline double originRadius(Bounds box){
    Vec3 extent{(std::max)(std::fabs(box.lo.x),std::fabs(box.hi.x)),(std::max)(std::fabs(box.lo.y),std::fabs(box.hi.y)),(std::max)(std::fabs(box.lo.z),std::fabs(box.hi.z))};
    return std::sqrt(dot(extent,extent));
}
inline bool broadPhase(Ray ray,Vec3 position,double radius){
    if(!valid(ray)||!finite(position)||!std::isfinite(radius)||radius<0)return false;
    double projection=dot(position-ray.origin,ray.direction)/dot(ray.direction,ray.direction);
    projection=(std::max)(0.0,(std::min)(ray.limit,projection));
    Vec3 delta=position-(ray.origin+ray.direction*projection);
    return dot(delta,delta)<=radius*radius;
}
}
