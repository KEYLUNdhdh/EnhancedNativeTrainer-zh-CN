#pragma once
// Exercise the actual seat controller. Native effects remain simulated.
void seatCorpseDriverRepro(){
    setup();spawnedENTBodyguards={3};
    fake::a(2).dead=true;fake::a(2).sitting=false;fake::a(2).inVehicle=0;fake::a(2).sittingAny=0;
    fake::deadLeaveFails=true;
    request_vehicle_seat_change(-1);
    CHECK(fake::a(1).seat==-1);
    CHECK(fake::a(2).dead);CHECK(fake::a(2).exists);CHECK(fake::a(2).car==0);
    CHECK(fake::a(3).seat==1);CHECK(!vehicle_seat_change_busy());
}
void seatCorpseSuccessTests(){
    for(bool guard:{false,true})for(bool staleFlags:{false,true}){
        setup();spawnedENTBodyguards=guard?std::vector<Ped>{2,3}:std::vector<Ped>{3};
        fake::a(2).dead=true;fake::a(2).sitting=false;fake::a(2).flags[17]=true;
        fake::a(4).seat=2;fake::a(4).flags[17]=true;fake::a(4).taskHash=55;
        fake::a(2).inVehicle=staleFlags?1:0;fake::a(2).sittingAny=staleFlags?1:0;
        fake::forceKeepRawVehicle=staleFlags;fake::deadLeaveFails=true;
        auto vehicle=fake::a(10).position;auto count=fake::actors.size();auto time=fake::time;
        request_vehicle_seat_change(-1);
        CHECK(fake::a(1).seat==-1);CHECK(fake::a(2).seat==-2);CHECK(fake::a(2).car==0);
        CHECK(fake::a(2).dead&&fake::a(2).exists);CHECK(fake::a(2).flags[17]);
        CHECK(fake::actors.size()==count);CHECK(fake::time==time);CHECK(same(vehicle,fake::a(10).position));
        CHECK(fake::a(3).seat==1);CHECK(fake::a(4).seat==2);CHECK(fake::a(4).flags[17]&&fake::a(4).taskHash==55);
        CHECK(fake::forceCalls.size()==1);CHECK(fake::forceCalls[0].ped==2);CHECK(fake::forceCalls[0].position.x<-1.0f);
        CHECK(fake::leaveCalls==0);CHECK(fake::immediateClearPeds.size()==1&&fake::immediateClearPeds[0]==2);
        CHECK(fake::seatCalls.size()==1&&fake::seatCalls[0].ped==1);
        CHECK(seatForceLog("dead_driver=1"));CHECK(seatForceLog("event=completed"));CHECK(!vehicle_seat_change_busy());
    }
    // Death may clear the raw vehicle getter as well as sitting flags.
    setup();fake::a(2).dead=true;fake::a(2).reportedCar=0;fake::a(2).sitting=false;
    fake::a(2).inVehicle=0;fake::a(2).sittingAny=0;request_vehicle_seat_change(-1);
    CHECK(fake::a(1).seat==-1);CHECK(fake::a(2).dead&&fake::a(2).car==0);
    // A clear that already vacated the body needs no duplicate coordinate move.
    setup();fake::a(2).dead=true;fake::immediateClearVacates=true;request_vehicle_seat_change(-1);
    CHECK(fake::a(1).seat==-1);CHECK(fake::forceCalls.empty());CHECK(fake::leaveCalls==0);
    // Existing P11 ownership is released through its normal handoff.
    begin();fake::a(2).dead=true;request_vehicle_seat_change(-1);
    CHECK(session.phase==Phase::Idle);CHECK(fake::stops==0);CHECK(fake::a(1).seat==-1);
    int nav=fake::navCalls;tick(2000);CHECK(fake::navCalls==nav);
    // Hotkey cycling from the last passenger seat reaches the same path.
    setup();fake::a(1).seat=2;fake::a(2).dead=true;cycle_vehicle_seat();
    CHECK(fake::a(1).seat==-1);CHECK(fake::a(2).car==0);CHECK(fake::a(3).seat==1);
}
void seatCorpseDelayedTests(){
    setup();fake::a(2).dead=true;fake::forceWarpDelay=2;fake::enterDelay=2;
    request_vehicle_seat_change(-1);CHECK(vehicle_seat_change_busy());CHECK(vehicle_seat_change_reserves(2));
    CHECK(fake::a(1).seat==0);CHECK(fake::forceCalls.size()==1);CHECK(fake::seatCalls.empty());
    for(int i=0;i<5;++i)seatFrame();
    CHECK(fake::a(1).seat==-1);CHECK(fake::a(2).dead&&fake::a(2).car==0);CHECK(!vehicle_seat_change_busy());
    CHECK(fake::forceCalls.size()==1);CHECK(fake::seatCalls.size()==1);CHECK(fake::leaveCalls==0);
    // Free seat is insufficient if the body did not clear the physical cabin.
    setup();fake::a(2).dead=true;fake::forceWarpDelay=1;request_vehicle_seat_change(-1);
    seatEngineFrame();fake::a(2).position=fake::a(10).position;maintain_vehicle_seat_change();
    CHECK(fake::a(1).seat==0);CHECK(vehicle_seat_change_busy());CHECK(fake::seatCalls.empty());
    seatFrame(1000);CHECK(fake::a(1).seat==0);CHECK(!vehicle_seat_change_busy());CHECK(fake::a(2).dead);
    // Driver reservations by other tasks are respected even after corpse exit.
    setup();fake::a(2).dead=true;fake::forceWarpDelay=1;request_vehicle_seat_change(-1);
    seatEngineFrame();fake::entering[{10,-1}]=true;maintain_vehicle_seat_change();
    CHECK(fake::a(1).seat==0);CHECK(fake::seatCalls.empty());
    fake::entering[{10,-1}]=false;maintain_vehicle_seat_change();CHECK(fake::a(1).seat==-1);
}
void seatCorpseFailureTests(){
    // No retry loop and no attempt to put a corpse back into either seat.
    for(bool playerMoveFailure:{false,true}){
        setup();fake::a(2).dead=true;fake::forceWarpFails=!playerMoveFailure;fake::playerEnterFails=playerMoveFailure;
        request_vehicle_seat_change(-1);seatFrame(1000);
        CHECK(fake::a(1).seat==0);CHECK(!vehicle_seat_change_busy());CHECK(fake::forceCalls.size()==1);
        CHECK(fake::a(2).dead&&fake::a(2).exists);CHECK(fake::leaveCalls==0);
        for(const auto& op:fake::seatCalls)CHECK(op.ped==1);
        CHECK(seatForceLog("event=rollback-player-restored-dead-driver"));
    }
    for(int fault=0;fault<4;++fault){
        setup();fake::a(2).dead=true;fake::forceWarpDelay=1;request_vehicle_seat_change(-1);
        seatEngineFrame();
        if(fault==0)fake::a(2).dead=false;
        if(fault==1)fake::a(2).model=987;
        if(fault==2)fake::a(2).exists=false;
        if(fault==3){fake::a(11).vehicle=true;fake::a(2).car=11;fake::a(2).seat=-1;}
        maintain_vehicle_seat_change();
        CHECK(fake::a(1).seat==0);CHECK(!vehicle_seat_change_busy());CHECK(fake::seatCalls.empty());
        CHECK(fake::forceCalls.size()==1);
    }
    // A newly occupied driver seat is never overwritten.
    setup();fake::a(2).dead=true;fake::forceWarpDelay=1;request_vehicle_seat_change(-1);
    seatEngineFrame();fake::a(4).seat=-1;maintain_vehicle_seat_change();
    CHECK(fake::a(4).seat==-1);CHECK(fake::a(1).seat==0);CHECK(fake::seatCalls.empty());CHECK(!vehicle_seat_change_busy());
    setup();fake::a(2).dead=true;fake::forceWarpDelay=1;request_vehicle_seat_change(-1);
    cancel_vehicle_seat_change("cancel-corpse");cancel_vehicle_seat_change("cancel-corpse");
    CHECK(!vehicle_seat_change_busy());CHECK(fake::a(1).seat==0);CHECK(fake::forceCalls.size()==1);
    // Geometry and identity guards run before any coordinate write.
    setup();fake::a(2).dead=true;fake::modelBoxes[123]={{NAN,-2,-1},{1,2,1}};request_vehicle_seat_change(-1);
    CHECK(fake::forceCalls.empty());CHECK(fake::a(1).seat==0);CHECK(!vehicle_seat_change_busy());
    for(int fault=0;fault<2;++fault){
        setup();fake::a(2).dead=fault==0;fake::a(2).otherPlayer=fault==0;fake::a(2).dying=fault==1;
        request_vehicle_seat_change(-1);CHECK(fake::a(1).seat==0);CHECK(fake::forceCalls.empty());CHECK(fake::immediateClearPeds.empty());
    }
    setup();fake::a(2).dead=true;fake::time=0xffffff00u;fake::forceWarpFails=true;request_vehicle_seat_change(-1);seatFrame(1000);
    CHECK(!vehicle_seat_change_busy());CHECK(fake::a(1).seat==0);CHECK(fake::forceCalls.size()==1);
}
void seatCorpseAllTests(){seatCorpseDriverRepro();seatCorpseSuccessTests();seatCorpseDelayedTests();seatCorpseFailureTests();}
