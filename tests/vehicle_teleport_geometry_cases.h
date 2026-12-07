void gunGeometryTests(){
    namespace g=vehicle_teleport_geometry;
    g::Interval hit;g::Bounds box{{-1,10,-1},{1,12,1}};
    CHECK(g::intersect({{0,0,0},{0,1,0},2000},box,hit));CHECK(hit.enter==10);CHECK(hit.exit==12);
    CHECK(!g::intersect({{2,0,0},{0,1,0},2000},box,hit)); // parallel outside
    CHECK(g::intersect({{1,0,0},{0,1,0},2000},box,hit));CHECK(hit.enter==10); // exact edge
    CHECK(g::intersect({{0,11,0},{0,1,0},2000},box,hit));CHECK(hit.enter==0);CHECK(hit.exit==1);
    CHECK(g::intersect({{0,20,0},{0,-1,0},2000},box,hit));CHECK(hit.enter==8);CHECK(hit.exit==10);
    CHECK(!g::intersect({{0,20,0},{0,1,0},2000},box,hit));
    CHECK(g::intersect({{0,0,0},{0,1,0},10},box,hit));CHECK(hit.enter==10);CHECK(hit.exit==10);
    CHECK(!g::intersect({{0,0,0},{0,1,0},9.99},box,hit));
    // Transformed directions preserve ray t, even if not unit length locally.
    CHECK(g::intersect({{0,0,0},{0,2,0},2000},box,hit));CHECK(hit.enter==5);CHECK(hit.exit==6);
    CHECK(g::intersect({{-20,0,0},{1,0,0},2000},{{30,-2,-2},{40,2,2}},hit));CHECK(hit.enter==50);CHECK(hit.exit==60);
    CHECK(!g::intersect({{NAN,0,0},{0,1,0},2000},box,hit));
    CHECK(!g::intersect({{0,0,0},{0,INFINITY,0},2000},box,hit));
    CHECK(!g::intersect({{0,0,0},{0,0,0},2000},box,hit));
    CHECK(!g::intersect({{0,0,0},{0,1,0},-1},box,hit));
    CHECK(!g::intersect({{0,0,0},{0,1,0},2000},{{0,0,0},{0,1,1}},hit));
    CHECK(!g::intersect({{0,0,0},{0,1,0},2000},{{2,0,0},{1,1,1}},hit));
    CHECK(!g::intersect({{0,0,0},{0,1,0},2000},{{0,0,0},{INFINITY,1,1}},hit));
    CHECK(g::broadPhase({{0,0,0},{0,1,0},2000},{0,2010,0},11));
    CHECK(!g::broadPhase({{0,0,0},{0,1,0},2000},{0,2012,0},11));
    CHECK(g::broadPhase({{0,0,0},{0,1,0},2000},{100,200,0},101));
}
