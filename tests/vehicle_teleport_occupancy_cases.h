// Reproduce on-foot input with the old vehicle still returned by the getter.
// Exercise real update -> async ray -> request -> seating, not a helper alone.
void gunOccupancyReproTests(){
    for(Vehicle target:{20,10}) {
        gunSetup();fake::a(1).reportedCar=10;fake::aim=target;
        gunRayEnable();gunRayDown(true,INPUT_ATTACK);
        CHECK(fake::rayStarts==1);
        update_vehicle_teleport_gun();
        CHECK(fake::a(1).car==target);CHECK(fake::a(1).seat>=0);
        CHECK(fake::seatCalls.size()==1);CHECK(gunHasLog("event=target-accepted"));
        CHECK(gunHasLog("event=completed"));CHECK(!vehicle_teleport_gun_busy());
        CHECK(!gunHasLog("reason=source-not-seated"));CHECK(!gunHasLog("reason=same-vehicle"));
    }
}

void gunOccupancyRequestReproTest(Vehicle target){
    gunSetup();fake::a(1).reportedCar=10;
    vehicle_teleport_local::request(target);
    CHECK(fake::seatCalls.size()==1);CHECK(fake::a(1).car==target);
    CHECK(gunHasLog("event=target-accepted"));CHECK(gunHasLog("event=completed"));
}

void gunOccupancyInputAndSnapshotTests(){
    // On-foot aliases and a delayed move both ignore an unoccupied old handle.
    for(int control:{INPUT_ATTACK,INPUT_ATTACK2})for(int delay:{0,2}) {
        gunSetup();fake::a(1).reportedCar=10;fake::enterDelay=delay;
        gunRayEnable();gunRayDown(false,control);
        CHECK(fake::rayStarts==1);CHECK(vehicle_teleport_local::aimQuery.source==0);
        CHECK(vehicle_teleport_local::aimQuery.seat==-2);
        CHECK(gunHasLog("raw_vehicle=10 actual_seat=-2 in_any_vehicle=0 sitting_in_any_vehicle=0 getting_into_vehicle=0 sitting_in_vehicle=0 ride_state=on-foot resolved_vehicle=0 resolved_seat=-2"));
        CHECK(gunHasLog("controls=24,257"));
        update_vehicle_teleport_gun();CHECK(fake::seatCalls.size()==1);
        if(delay){CHECK(vehicle_teleport_gun_busy());gunFrame();gunFrame();}
        CHECK(fake::a(1).car==20);CHECK(!vehicle_teleport_gun_busy());
    }
    // A stale getter changing while walking is not a change of ride context.
    gunSetup();gunTarget(21);fake::a(1).reportedCar=10;fake::rayPending=2;
    gunRayEnable();gunRayDown(true,INPUT_ATTACK);fake::a(1).reportedCar=21;
    update_vehicle_teleport_gun();fake::a(1).reportedCar=0;update_vehicle_teleport_gun();
    update_vehicle_teleport_gun();CHECK(fake::a(1).car==20);CHECK(fake::rayStarts==1);
    CHECK(!gunHasLog("event=ray-cancelled"));
    // Confirmed occupants keep their actual seat and driver/passenger aliases.
    for(int seat:{-1,0,2}) {
        gunSetup(true);if(seat==-1)fake::a(2).car=0;fake::a(1).seat=seat;
        gunRayEnable();gunRayDown(true,seat==-1?INPUT_VEH_ATTACK:INPUT_VEH_PASSENGER_ATTACK);
        CHECK(fake::rayStarts==1);CHECK(vehicle_teleport_local::aimQuery.source==10);
        CHECK(vehicle_teleport_local::aimQuery.seat==seat);
        CHECK(gunHasLog("ride_state=seated resolved_vehicle=10"));
        update_vehicle_teleport_gun();CHECK(fake::a(1).car==20);CHECK(fake::seatCalls.size()==1);
    }
    gunSetup(true);fake::aim=10;gunStart();CHECK(fake::seatCalls.empty());CHECK(gunHasLog("reason=same-vehicle"));
    // Unrelated attack aliases cannot start another request in a seated context.
    gunSetup(true);gunRayEnable();gunRayDown(true,INPUT_ATTACK);update_vehicle_teleport_gun();
    CHECK(fake::rayStarts==0);CHECK(fake::seatCalls.empty());
}

void gunOccupancyUnsettledTests(){
    // Missing seats, leaving, entering, conflicting flags and invalid handles
    // never become on-foot merely because the seat scan returns -2.
    for(int fault=0;fault<11;++fault) {
        gunSetup(true);
        if(fault==0)fake::a(1).sitting=false; // leaving, still occupies source seat
        if(fault==1){fake::a(1).car=0;fake::a(1).seat=-2;fake::a(1).reportedCar=10;fake::a(1).inVehicle=1;}
        if(fault==2){fake::a(1).car=0;fake::a(1).seat=-2;fake::a(1).reportedCar=10;fake::a(1).sittingAny=1;}
        if(fault==3)fake::a(1).gettingIn=true;
        if(fault==4){fake::a(1).car=0;fake::a(1).seat=-2;fake::a(1).reportedCar=10;fake::a(1).gettingIn=true;}
        if(fault==5){fake::a(1).car=0;fake::a(1).seat=-2;fake::a(1).gettingIn=true;}
        if(fault==6){fake::a(1).reportedCar=0;fake::a(1).inVehicle=1;}
        if(fault==7)fake::a(1).reportedCar=9999;
        if(fault==8){fake::a(1).sitting=false;fake::a(1).inVehicle=0;fake::a(1).sittingAny=0;}
        if(fault==9)fake::a(1).inVehicle=0;
        if(fault==10){fake::a(1).sitting=false;fake::a(1).sittingAny=1;}
        gunRayEnable();
        for(int control:{INPUT_ATTACK,INPUT_ATTACK2,INPUT_VEH_ATTACK,INPUT_VEH_ATTACK2,INPUT_VEH_PASSENGER_ATTACK})gunRayDown(true,control);
        CHECK(fake::rayStarts==0);CHECK(fake::seatCalls.empty());CHECK(fake::suppressed>0);
        CHECK(gunHasLog("ride_state=transition-or-inconsistent"));
        vehicle_teleport_local::request(20);CHECK(fake::seatCalls.empty());CHECK(gunHasLog("reason=source-state-unsettled"));
        // Settling does not turn a held key into a queued request.
        fake::a(1).car=0;fake::a(1).seat=-2;fake::a(1).reportedCar=10;
        fake::a(1).inVehicle=0;fake::a(1).sittingAny=0;fake::a(1).gettingIn=false;fake::a(1).sitting=false;
        for(int i=0;i<3;++i)gunRayDown(false,INPUT_ATTACK);
        CHECK(fake::rayStarts==0);gunRelease();gunRayDown(false,INPUT_ATTACK);update_vehicle_teleport_gun();
        CHECK(fake::a(1).car==20);CHECK(fake::rayStarts==1);
    }
    // A genuinely on-foot actor may also have an invalid stale raw handle.
    gunSetup();fake::a(1).reportedCar=9999;gunStart();CHECK(fake::a(1).car==20);CHECK(fake::seatCalls.size()==1);
}

void gunOccupancyQueryLifecycleTests(){
    for(int fault=0;fault<5;++fault) {
        gunSetup();fake::a(1).reportedCar=10;gunRayEnable();fake::rayPending=3;gunRayDown(true,INPUT_ATTACK);
        CHECK(fake::rayStarts==1);
        if(fault==0)fake::a(1).gettingIn=true;
        if(fault==1)fake::a(1).inVehicle=1;
        if(fault==2)fake::a(1).sittingAny=1;
        if(fault==3){fake::a(1).car=10;fake::a(1).seat=0;}
        if(fault==4){fake::a(1).car=10;fake::a(1).seat=0;fake::a(1).sitting=false;}
        update_vehicle_teleport_gun();CHECK(gunHasLog("event=ray-cancelled"));CHECK(fake::seatCalls.empty());
        fake::a(1).car=0;fake::a(1).seat=-2;fake::a(1).inVehicle=0;fake::a(1).sittingAny=0;fake::a(1).gettingIn=false;
        for(int i=0;i<6;++i)update_vehicle_teleport_gun();
        CHECK(fake::rayJobs.empty());CHECK(fake::seatCalls.empty());CHECK(gunHasLog("event=ray-discarded"));
        gunRelease();fake::rayPending=0;gunRayDown(false,INPUT_ATTACK);update_vehicle_teleport_gun();
        CHECK(fake::a(1).car==20);CHECK(fake::rayStarts==2);
    }
    // Loss of sitting evidence invalidates a seated snapshot even when the
    // vehicle getter and seat index have not changed. pollQuery owns this check.
    gunSetup(true);gunRayEnable();fake::rayPending=1;gunRayDown();fake::a(1).sittingAny=0;
    vehicle_teleport_local::pollQuery();CHECK(gunHasLog("reason=query-context-changed"));
    fake::a(1).sittingAny=-1;update_vehicle_teleport_gun();
    CHECK(fake::seatCalls.empty());CHECK(fake::rayJobs.empty());
}

void gunOccupancyNpcTests(){
    // The departed passenger's old getter must not block vacating or recovery.
    for(int leaveDelay:{0,2})for(bool failPlayer:{false,true}) {
        gunSetup(true);gunFull();fake::a(6).reportedCar=20;fake::leaveDelay=leaveDelay;fake::playerEnterFails=failPlayer;
        gunStart();if(leaveDelay){gunFrame();gunFrame();}
        CHECK(fake::leaveCalls==1);CHECK(gunHasLog("event=npc-exit-observed"));
        CHECK(gunHasLog("npc_raw_vehicle=20 npc_actual_seat=-2 npc_in_any_vehicle=0"));
        if(failPlayer){CHECK(vehicle_teleport_gun_busy());gunFrame(1000);CHECK(fake::a(1).car==10);CHECK(fake::a(6).car==20);CHECK(fake::a(6).seat==0);CHECK(fake::seatCalls.size()==3);}
        else {CHECK(fake::a(1).car==20);CHECK(fake::a(6).car==0);CHECK(fake::a(6).reportedCar==20);CHECK(fake::seatCalls.size()==2);}
        CHECK(!vehicle_teleport_gun_busy());
    }
    for(int fault=0;fault<4;++fault) {
        gunSetup();gunFull();fake::a(6).reportedCar=20;fake::leaveDelay=1;gunStart();seatEngineFrame();
        if(fault==0)fake::a(6).gettingIn=true;
        if(fault==1)fake::a(6).inVehicle=1;
        if(fault==2)fake::a(6).sittingAny=1;
        if(fault==3){gunTarget(21);fake::a(6).car=21;fake::a(6).seat=0;fake::a(6).reportedCar=21;}
        update_vehicle_teleport_gun();CHECK(!vehicle_teleport_gun_busy());CHECK(fake::seatCalls.size()==1);
        CHECK(fake::a(1).car==0);CHECK(!gunHasLog("event=npc-exit-observed"));
    }
    // Confirmed exit followed by another entry/seat acquisition prevents restore.
    for(int fault=0;fault<2;++fault) {
        gunSetup(true);gunFull();fake::a(6).reportedCar=20;fake::playerEnterFails=true;gunStart();
        if(fault==0)fake::a(6).gettingIn=true;
        else {gunTarget(21);fake::a(6).car=21;fake::a(6).seat=0;fake::a(6).reportedCar=21;}
        gunFrame(1000);CHECK(fake::seatCalls.size()==2);CHECK(!vehicle_teleport_gun_busy());
    }
    // A pedestrian's old raw vehicle does not make that pedestrian a target occupant.
    gunSetup();fake::a(6).car=0;fake::a(6).seat=-2;fake::a(6).reportedCar=20;fake::aim=6;
    gunStart();CHECK(fake::seatCalls.empty());CHECK(gunHasLog("event=hit-ped-context"));CHECK(gunHasLog("reason=invalid-target-vehicle"));
}

void gunOccupancyRollbackAndP11Tests(){
    // Retain the original bounded ownership while occupancy has settled and
    // sitting/membership flags have not, including a rollback at 999/1000ms.
    for(bool settle:{false,true}) {
        begin();gunTarget();fake::enterDelay=1;gunStart();
        fake::a(1).sitting=false;fake::a(1).inVehicle=0;fake::a(1).sittingAny=0;
        gunFrame();CHECK(session.phase==Phase::Driving);CHECK(vehicle_seat_change_keeps_passenger(1,10));
        fake::enterDelay=0;gunFrame(1000);Tick rollbackAt=vehicle_teleport_local::tx.rollbackAt;
        auto requestId=vehicle_teleport_local::tx.id;int calls=static_cast<int>(fake::seatCalls.size());
        CHECK(fake::a(1).car==10);CHECK(vehicle_teleport_gun_busy());CHECK(session.phase==Phase::Driving);
        cancel_vehicle_teleport_gun("repeat-with-unsettled-membership");gunFrame(999);
        CHECK(vehicle_teleport_local::tx.rollbackAt==rollbackAt);CHECK(vehicle_teleport_local::tx.id==requestId);
        CHECK(vehicle_seat_change_keeps_passenger(1,10));CHECK(fake::stops==0);CHECK(fake::navCalls==1);
        fake::a(1).sitting=true;gunFrame(0);CHECK(vehicle_teleport_gun_busy()); // Specific sitting alone is not all evidence.
        if(settle){fake::a(1).inVehicle=-1;fake::a(1).sittingAny=-1;gunFrame(0);CHECK(session.phase==Phase::Driving);CHECK(fake::stops==0);}
        else {gunFrame(1);CHECK(fake::time-rollbackAt==1000);CHECK(!vehicle_seat_change_keeps_passenger(1,10));}
        CHECK(!vehicle_teleport_gun_busy());CHECK(static_cast<int>(fake::seatCalls.size())==calls);
    }
    // Preserve the pre-existing zero-getter/source-occupancy exception only
    // after this transaction has issued its move. Driver cancellation is real.
    begin();gunTarget();fake::enterDelay=4;gunStart();fake::a(1).reportedCar=0;
    gunFrame();CHECK(vehicle_teleport_gun_busy());CHECK(vehicle_seat_change_keeps_passenger(1,10));CHECK(session.phase==Phase::Driving);
    fake::a(2).dead=true;gunFrame();CHECK(session.phase==Phase::Idle);
}

void gunOccupancyAllTests(){
    gunOccupancyReproTests();gunOccupancyRequestReproTest(20);gunOccupancyRequestReproTest(10);
    gunOccupancyInputAndSnapshotTests();gunOccupancyUnsettledTests();gunOccupancyQueryLifecycleTests();
    gunOccupancyNpcTests();gunOccupancyRollbackAndP11Tests();
}
