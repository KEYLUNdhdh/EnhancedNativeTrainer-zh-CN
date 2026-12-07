// Tracer bullets run the production input/ray/transaction entry point.
void gunHybridReproTest(){
    gunSetup();fake::a(20).position={0,500,30};fake::rayHit=false;fake::vehiclePool={20};
    gunStart();for(int i=0;i<4;++i)gunFrame(0);
    CHECK(fake::a(1).car==20);
}
void gunDriverPriorityReproTest(){
    gunSetup();fake::a(5).car=0;gunStart();CHECK(fake::a(1).car==20);CHECK(fake::a(1).seat==-1);
}
void gunDeadDriverReproTest(){
    gunSetup();fake::a(5).dead=true;gunStart();for(int i=0;i<3;++i)gunFrame(0);
    CHECK(fake::a(1).seat==-1);CHECK(fake::a(5).exists);CHECK(fake::a(5).dead);CHECK(fake::a(5).car==0);
}
