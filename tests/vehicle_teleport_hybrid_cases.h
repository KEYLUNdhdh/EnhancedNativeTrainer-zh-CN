void hybridSetup(){gunSetup();fake::rayHit=false;fake::a(20).position={0,500,30};fake::vehiclePool={20};gunRayEnable();}
void hybridFinish(){for(int i=0;i<5;++i)update_vehicle_teleport_gun();}
void hybridSelect(){int before=fake::rayStarts;gunRayDown(true,INPUT_ATTACK);update_vehicle_teleport_gun();CHECK(fake::rayStarts==before+2);CHECK(fake::rayJobs.size()==1);}
void gunHybridNativePriorityTests(){
    for(int hit:{20,6}){
        gunSetup();gunTarget(21);fake::a(21).position={0,10,30};fake::vehiclePool={21};fake::aim=hit;
        if(hit==6){fake::a(6).car=20;fake::a(6).seat=1;}
        gunStart();CHECK(fake::a(1).car==20);CHECK(fake::poolReads==0);CHECK(fake::rayStarts==1);
        CHECK(gunHasLog("detection_method=native"));
    }
    gunSetup();gunFull();for(int p:{6,7,8})fake::a(p).otherPlayer=true;
    gunTarget(21);fake::a(21).position={0,10,30};fake::vehiclePool={21};gunStart();
    CHECK(fake::seatCalls.empty());CHECK(fake::poolReads==0);CHECK(fake::rayStarts==1);CHECK(gunHasLog("reason=no-safe-seat"));
    begin();fake::a(1).car=0;fake::a(1).seat=-2;gunTarget();fake::vehiclePool={20};fake::aim=10;
    gunStart();CHECK(fake::seatCalls.empty());CHECK(fake::poolReads==0);CHECK(gunHasLog("reason=target-P11-owned"));
}
void gunHybridGeometrySelectionTests(){
    hybridSetup();gunTarget(21);fake::a(21).position={0,100,30};fake::vehiclePool={20,21};
    hybridSelect();hybridFinish();CHECK(fake::a(1).car==21);CHECK(fake::poolReads==1);CHECK(gunHasLog("selected_entry_depth=108"));
    // Centre 500 is farther than centre 100, but its long body starts first.
    hybridSetup();gunTarget(21);fake::a(21).model=789;fake::a(21).position={0,100,30};
    fake::modelBoxes[456]={{-1,-450,-1},{1,1,1}};fake::vehiclePool={21,20};
    hybridSelect();hybridFinish();CHECK(fake::a(1).car==20);CHECK(gunHasLog("selected_entry_depth=60"));
    hybridSetup();fake::a(20).position={0,60,30};fake::modelBoxes[456]={{-1,20,-1},{1,25,1}};
    hybridSelect();hybridFinish();CHECK(fake::a(1).car==20);CHECK(gunHasLog("selected_entry_depth=90"));
    // Yaw, pitch and roll are supplied through the real Native adapter seam.
    for(int pose=0;pose<3;++pose){
        hybridSetup();fake::a(20).position={0,200,30};
        if(pose==0){fake::a(20).right={0,1,0};fake::a(20).forward={-1,0,0};fake::modelBoxes[456]={{-100,-1,-1},{100,1,1}};}
        if(pose==1){fake::a(20).forward={0,0,1};fake::a(20).up={0,-1,0};fake::modelBoxes[456]={{-1,-1,-50},{1,1,50}};}
        if(pose==2){fake::a(20).right={0,0,1};fake::a(20).up={-1,0,0};}
        hybridSelect();hybridFinish();CHECK(fake::a(1).car==20);
        CHECK(gunHasLog(pose==0?"selected_entry_depth=110":(pose==1?"selected_entry_depth=160":"selected_entry_depth=208")));
    }
    // Range applies to the intersecting body, including a centre past 2000m.
    hybridSetup();fake::a(20).position={0,2000,30};fake::modelBoxes[456]={{-1,-10,-1},{1,10,1}};
    hybridSelect();hybridFinish();CHECK(fake::a(1).car==20);CHECK(gunHasLog("selected_entry_depth=2000"));
    hybridSetup();fake::a(20).position={0,2000.5f,30};fake::modelBoxes[456]={{-1,-10,-1},{1,10,1}};
    gunRayDown();hybridFinish();CHECK(fake::seatCalls.empty());CHECK(fake::rayStarts==1);
    // Ties resolve by handle, independent of enumeration order and duplicates.
    for(bool reverse:{false,true}){
        hybridSetup();gunTarget(21);fake::a(21).position=fake::a(20).position;
        fake::vehiclePool=reverse?std::vector<Vehicle>{21,20,20}:std::vector<Vehicle>{20,21,21};
        hybridSelect();hybridFinish();CHECK(fake::a(1).car==20);CHECK(gunHasLog("obb_tests=2 obb_hits=2"));
    }
    hybridSetup();fake::a(1).reportedCar=20;hybridSelect();hybridFinish();CHECK(fake::a(1).car==20);
}
void gunHybridOcclusionAndPoolTests(){
    hybridSetup();fake::a(20).dead=true;fake::a(20).position={0,100,30};
    gunTarget(21);fake::a(21).position={0,500,30};fake::vehiclePool={20,21};
    gunRayDown();hybridFinish();CHECK(fake::seatCalls.empty()); // A loaded wreck may block even though it is not a valid target.
    // Do not look past the closest intersected box merely because it overlaps
    // a known blocker, even if another box fits in front of that blocker.
    hybridSetup();gunTarget(21);fake::a(21).model=789;fake::a(21).position={0,50,30};
    fake::a(20).position={0,100,30};fake::modelBoxes[456]={{-1,-90,-1},{1,100,1}};
    fake::vehiclePool={20,21};fake::rayHit=true;fake::aim=0;fake::rayPosition={0,100,30};
    gunRayDown();hybridFinish();CHECK(fake::seatCalls.empty());
    for(float obstructionY:{80.0f,101.95f,102.0f,102.05f,200.0f}){
        hybridSetup();fake::a(20).position={0,100,30};fake::rayHit=true;fake::aim=0;fake::rayPosition={0,obstructionY,30};
        gunRayDown();hybridFinish();
        if(obstructionY==200){CHECK(fake::a(1).car==20);CHECK(fake::rayStarts==2);}
        else {CHECK(fake::seatCalls.empty());CHECK(fake::rayStarts==1);}
    }
    hybridSetup();fake::rayHit=true;fake::aim=0;fake::rayPosition={1,100,30};gunRayDown();hybridFinish();
    CHECK(fake::poolReads==0);CHECK(fake::seatCalls.empty());CHECK(gunHasLog("reason=obb-uncertain-blocker"));
    for(int invalid=0;invalid<8;++invalid){
        hybridSetup();
        if(invalid==0)fake::modelBoxes[456]={{0,0,0},{0,1,1}};
        if(invalid==1)fake::modelBoxes[456]={{NAN,0,0},{1,1,1}};
        if(invalid==2)fake::a(20).up={NAN,0,0};
        if(invalid==3)fake::a(20).position={0,-100,30};
        if(invalid==4)fake::a(20).dead=true;
        if(invalid==5)fake::a(20).model=0;
        if(invalid==6)fake::a(20).exists=false;
        if(invalid==7)fake::a(20).vehicle=false;
        gunRayDown();hybridFinish();CHECK(fake::seatCalls.empty());CHECK(fake::rayStarts==1);
    }
    hybridSetup();fake::poolSaturated=true;gunRayDown();hybridFinish();
    CHECK(fake::seatCalls.empty());CHECK(fake::rayStarts==1);CHECK(gunHasLog("pool_truncated=1"));CHECK(gunHasLog("reason=pool-truncated"));
    hybridSetup();fake::poolInvalid=true;gunRayDown();hybridFinish();CHECK(fake::seatCalls.empty());CHECK(gunHasLog("reason=pool-invalid-count"));
    hybridSetup();fake::vehiclePool=std::vector<Vehicle>(128,20);hybridSelect();hybridFinish();
    CHECK(fake::poolReads==2);CHECK(fake::a(1).car==20);CHECK(gunHasLog("pool_count=128 pool_truncated=0"));
    // Actual source is excluded as a target and retained as blocking geometry.
    gunSetup(true);fake::a(10).position={0,50,30};fake::a(20).position={0,500,30};fake::rayHit=false;fake::vehiclePool={10,20};
    gunStart();hybridFinish();CHECK(fake::seatCalls.empty());CHECK(fake::poolReads==1);CHECK(gunHasLog("blocker_depth=58"));
    gunSetup(true);fake::a(10).position={1000,0,30};fake::a(10).up={NAN,0,0};
    fake::a(20).position={0,500,30};fake::rayHit=false;fake::vehiclePool={20};gunStart();hybridFinish();
    CHECK(fake::seatCalls.empty()); // Unknown source geometry must not disappear as a possible blocker.
}
void gunHybridVerificationAndCacheTests(){
    hybridSetup();gunTarget(21);fake::a(21).position={0,900,30};fake::vehiclePool={20,21};hybridSelect();
    fake::a(21).position={0,100,30};hybridFinish();
    CHECK(fake::seatCalls.empty());CHECK(fake::poolReads==1); // Recheck available occluders, without retargeting or a second enumeration.
    for(int fault=0;fault<5;++fault){
        hybridSetup();gunTarget(21);fake::a(21).position={0,900,30};fake::vehiclePool={20,21};hybridSelect();
        if(fault==0)fake::a(20).exists=false;
        if(fault==1)fake::a(20).model=789;
        if(fault==2)fake::a(20).position.x=1000;
        if(fault==3){auto& job=fake::rayJobs.begin()->second;job.hit=true;job.entity=0;job.position={0,80,30};}
        if(fault==4){auto& job=fake::rayJobs.begin()->second;job.hit=true;job.entity=21;job.position={0,80,30};}
        hybridFinish();CHECK(fake::seatCalls.empty());CHECK(fake::poolReads==1);CHECK(fake::rayStarts==2);
    }
    hybridSetup();hybridSelect();auto& self=fake::rayJobs.begin()->second;self.hit=true;self.entity=20;self.position={0,500,30};
    hybridFinish();CHECK(fake::a(1).car==20);CHECK(fake::poolReads==1);
    // Cache model bounds only; a second request must read the changed pose.
    hybridSetup();hybridSelect();hybridFinish();CHECK(fake::dimensionReads==1);
    fake::a(1).car=0;fake::a(1).seat=-2;fake::a(20).position={0,100,30};gunRelease();
    hybridSelect();hybridFinish();CHECK(fake::a(1).car==20);CHECK(fake::dimensionReads==1);CHECK(fake::poolReads==2);
    CHECK(gunHasLog("selected_entry_depth=108"));CHECK(gunHasLog("scan_elapsed_ms="));CHECK(gunHasLog("verification_elapsed_ms="));
}
void gunHybridLifecycleTests(){
    hybridSetup();hybridSelect();fake::rayJobs.begin()->second.pending=2;gunRelease();
    gunRayDown(true,INPUT_ATTACK);hybridFinish();CHECK(fake::a(1).car==20);CHECK(fake::rayStarts==2);CHECK(fake::poolReads==1);
    CHECK(gunHasLog("reason=query-busy"));CHECK(fake::seatCalls.size()==1);
    hybridSetup();fake::poolDelay=2000;gunRayDown();hybridFinish();
    CHECK(fake::seatCalls.empty());CHECK(fake::rayStarts==1);CHECK(gunHasLog("reason=obb-context-or-deadline-changed"));
    hybridSetup();gunRayDown();fake::rayStartFails=true;update_vehicle_teleport_gun();hybridFinish();
    CHECK(fake::seatCalls.empty());CHECK(fake::rayStarts==2);CHECK(gunHasLog("reason=obb-verification-start-failed"));
    for(int fault=0;fault<5;++fault){
        hybridSetup();hybridSelect();fake::rayJobs.begin()->second.pending=3;
        if(fault==0)fake::weapon=44;
        if(fault==1)fake::player=9;
        if(fault==2)fake::menu=true;
        if(fault==3)fake::a(1).gettingIn=true;
        if(fault==4)set_vehicle_teleport_gun(false);
        update_vehicle_teleport_gun();CHECK(gunHasLog("event=ray-cancelled"));
        fake::weapon=999;fake::player=1;fake::menu=false;fake::a(1).gettingIn=false;featureVehicleTeleportGun=true;
        hybridFinish();CHECK(fake::seatCalls.empty());CHECK(fake::rayJobs.empty());CHECK(fake::rayStarts==2);CHECK(fake::poolReads==1);
    }
    for(bool wrap:{false,true}){
        hybridSetup();if(wrap)fake::time=0xffffff00u;gunRayDown();fake::time+=1999;update_vehicle_teleport_gun();
        CHECK(fake::rayStarts==2);fake::time+=1;hybridFinish();
        CHECK(fake::seatCalls.empty());CHECK(gunHasLog("reason=query-timeout"));CHECK(fake::poolReads==1);
    }
    for(int invalid=0;invalid<3;++invalid){
        hybridSetup();
        if(invalid==0)fake::rayStatus=0;
        if(invalid==1){fake::rayPending=2;fake::time+=1;}
        if(invalid==2)fake::rayStartFails=true;
        gunRayDown();if(invalid==1){fake::time+=2000;}
        hybridFinish();CHECK(fake::seatCalls.empty());CHECK(fake::poolReads==0);
    }
}
void gunHybridAllTests(){
    const std::pair<const char*,void(*)()> cases[]={{"repro",gunHybridReproTest},{"native",gunHybridNativePriorityTests},{"selection",gunHybridGeometrySelectionTests},{"occlusion",gunHybridOcclusionAndPoolTests},{"verification",gunHybridVerificationAndCacheTests},{"lifecycle",gunHybridLifecycleTests}};
    for(const auto& test:cases)try{test.second();}catch(const std::exception& e){throw std::runtime_error(std::string(test.first)+": "+e.what());}
}
