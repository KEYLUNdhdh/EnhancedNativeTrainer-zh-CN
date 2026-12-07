#pragma once
#include "../../inc/types.h"
#include "vehicle_teleport_geometry.h"
#include <string>
#include <vector>

namespace vehicle_teleport_targeting {
using vehicle_teleport_geometry::Ray;
struct Blocker {bool known=false;double depth=2000;};
struct Diagnostics {
    int poolCount=0,broadCandidates=0,obbTests=0,obbHits=0;
    bool poolTruncated=false;
    double blockerDepth=2000,entryDepth=-1,scanMs=0,verificationMs=0;
    Vehicle selected=0;
    const char* method="native";
    const char* rejection="";
};
// Bounded request-local handles only. Never cache entity positions/poses.
struct Pick {Vehicle vehicle=0;Hash model=0;Blocker blocker;std::vector<Vehicle> scene;};
Ray snapshot(Vector3 origin,Vector3 direction);
bool obstruction(Ray ray,bool hit,Vector3 position,Blocker& blocker);
Pick scan(Ray ray,Vehicle source,Blocker blocker,Diagnostics& diagnostic);
bool revalidate(const Pick& pick,Ray ray,Vehicle source,Blocker freshBlocker,Diagnostics& diagnostic);
std::string fields(const Diagnostics& diagnostic);
void resetModelCache();
}
