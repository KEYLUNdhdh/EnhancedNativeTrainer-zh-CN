#pragma once

// These cases compile the production seat controller. Only the engine effects
// are simulated; they do not establish Enhanced physics/animation reliability.
bool seatForceLog(const std::string& needle){
    for(const auto& text:fake::logs)
        if(text.find("[vehicle-seats]")!=std::string::npos && text.find(needle)!=std::string::npos)return true;
    return false;
}
int seatForceLogCount(const std::string& needle){
    int count=0;for(const auto& text:fake::logs)
        if(text.find("[vehicle-seats]")!=std::string::npos && text.find(needle)!=std::string::npos)++count;
    return count;
}
void seatForceRefusedExitRepro(){
    setup();spawnedENTBodyguards={2};fake::leaveFails=true;
    request_vehicle_seat_change(1);
    CHECK(fake::a(1).seat==1);CHECK(fake::a(3).seat==0);
    CHECK(!vehicle_seat_change_busy());CHECK(!fake::forceCalls.empty());
}
void seatForceSameFrameTests(){
    seatForceRefusedExitRepro();
    for(bool guard:{false,true}){
        setup();spawnedENTBodyguards=guard ? std::vector<Ped>{2,3} : std::vector<Ped>{2};
        fake::a(4).seat=2;fake::a(4).flags[17]=true;fake::a(4).taskHash=55;
        fake::a(3).taskHash=66;fake::a(3).task=1;fake::leaveFails=true;
        const auto count=fake::actors.size();auto stamp=fake::time;
        request_vehicle_seat_change(1);
        seatsAt(1,0);CHECK(fake::time==stamp);CHECK(!vehicle_seat_change_busy());
        CHECK(fake::actors.size()==count);CHECK(fake::a(2).seat==-1);CHECK(fake::a(4).seat==2);
        CHECK(fake::a(4).flags[17]);CHECK(fake::a(4).taskHash==55);
        CHECK(fake::a(3).taskHash!=66);CHECK(!fake::a(3).flags[17]);
        CHECK(fake::immediateClearPeds.size()==2);CHECK(fake::forceCalls.size()==1);
        for(auto ped:fake::immediateClearPeds)CHECK(ped==3);
        for(const auto& op:fake::seatCalls)CHECK(op.leave || op.seat==0 || op.seat==1);
        CHECK(seatForceLog(guard?"was_guard=1":"was_guard=0"));
        CHECK(seatForceLog("event=force-warp-issued"));CHECK(seatForceLog("event=force-vacate-confirmed"));
        CHECK(seatForceLog("event=completed"));CHECK(fake::seatQueue.empty());
        for(int i=0;i<4;++i)seatFrame();
        seatsAt(1,0);CHECK(fake::leaveCalls==1);CHECK(fake::forceCalls.size()==1);
    }
    // Respect a restriction which predated this module.
    setup();fake::a(3).flags[17]=true;fake::leaveFails=true;request_vehicle_seat_change(1);
    seatsAt(1,0);CHECK(fake::a(3).flags[17]);CHECK(!seatForceLog("event=npc-events-released"));
    // Do not move an already-vacated pedestrian a second time.
    setup();fake::immediateClearVacates=true;fake::forceKeepRawVehicle=true;request_vehicle_seat_change(1);
    seatsAt(1,0);CHECK(fake::leaveCalls==0);CHECK(fake::forceCalls.empty());CHECK(fake::immediateClearPeds.size()==1);
    setup();request_vehicle_seat_change(1);seatsAt(1,0);CHECK(fake::forceCalls.empty());
}
void seatForceDriverAndMovingTests(){
    // An unregistered driver follows the same forced mechanism.
    setup();spawnedENTBodyguards={3};fake::leaveFails=true;request_vehicle_seat_change(-1);
    CHECK(fake::a(1).seat==-1);CHECK(fake::a(2).seat==0);CHECK(fake::a(3).seat==1);
    CHECK(fake::forceCalls.size()==1);CHECK(fake::forceCalls[0].ped==2);
    CHECK(fake::forceCalls[0].position.x < -1.0f);CHECK(fake::navCalls==0);
    CHECK(!fake::a(2).flags[17]);
    // Official P11 handoff remains one-way even after a forced-exit failure.
    begin();fake::leaveFails=true;request_vehicle_seat_change(-1);
    CHECK(session.phase==Phase::Idle);CHECK(fake::stops==1);
    CHECK(fake::a(1).seat==-1);CHECK(fake::a(2).seat==0);
    int nav=fake::navCalls;tick(10000);CHECK(fake::navCalls==nav);
    begin();fake::leaveFails=true;fake::forceWarpFails=true;request_vehicle_seat_change(-1);
    seatFrame(1000);CHECK(session.phase==Phase::Idle);CHECK(fake::a(1).seat==0);CHECK(fake::a(2).seat==-1);
    CHECK(seatForceLog("event=rollback-restored"));CHECK(fake::stops==1);
    // The temporary outside point uses the moving vehicle's current basis.
    setup();fake::speed=65;fake::a(10).position={1000,600,40};
    fake::a(10).right={0,-1,0};fake::a(10).forward={1,0,0};
    fake::a(3).position=fake::a(10).position;
    auto vehiclePosition=fake::a(10).position;auto forward=fake::a(10).forward;
    fake::leaveFails=true;request_vehicle_seat_change(1);
    seatsAt(1,0);CHECK(fake::forceCalls.size()==1);
    CHECK(fake::forceCalls[0].position.y>601.0f);
    CHECK(same(fake::a(10).position,vehiclePosition));CHECK(same(fake::a(10).forward,forward));
    CHECK(fake::speed==65);CHECK(seatForceLog("vehicle_speed=65"));
}
void seatForceRideTests(){
    setup();fake::leaveFails=true;fake::forceKeepRawVehicle=true;request_vehicle_seat_change(1);
    seatsAt(1,0);CHECK(seatForceLog("npc_raw_vehicle=10 npc_actual_seat=-2 npc_in_any_vehicle=0"));
    CHECK(seatForceLog("npc_ride_state=on-foot"));
    // A proved on-foot state may also carry a different old handle.
    setup();fake::leaveFails=true;fake::forceWarpDelay=1;request_vehicle_seat_change(1);
    seatEngineFrame();fake::a(11).vehicle=true;fake::a(11).car=0;fake::a(3).reportedCar=11;
    maintain_vehicle_seat_change();seatsAt(1,0);CHECK(!vehicle_seat_change_busy());
    // Missing seat occupancy alone does not prove that an NPC is on foot.
    setup();fake::leaveFails=true;fake::forceWarpDelay=1;request_vehicle_seat_change(1);
    seatEngineFrame();fake::a(3).reportedCar=10;fake::a(3).inVehicle=1;
    maintain_vehicle_seat_change();CHECK(vehicle_seat_change_busy());CHECK(fake::a(1).seat==0);
    CHECK(fake::seatCalls.size()==1);CHECK(seatForceLog("npc_ride_state=transition-or-inconsistent"));
    fake::a(3).inVehicle=-1;maintain_vehicle_seat_change();seatsAt(1,0);
    // A real external vehicle must not be mistaken for an old handle.
    setup();fake::leaveFails=true;fake::forceWarpDelay=1;request_vehicle_seat_change(1);
    seatEngineFrame();fake::a(11).vehicle=true;fake::a(11).car=0;
    fake::a(3).car=11;fake::a(3).seat=-1;maintain_vehicle_seat_change();
    CHECK(fake::a(3).car==11);CHECK(fake::a(1).seat==0);
    CHECK(fake::forceCalls.size()==1);CHECK(!fake::a(3).flags[17]);
    CHECK(seatForceLog("event=identity-or-vehicle-changed"));
    // Entry/exit inconsistencies cannot admit a new swap.
    for(int state=0;state<3;++state){
        setup();
        if(state==0){fake::a(1).car=0;fake::a(1).seat=-2;fake::a(1).reportedCar=10;}
        if(state==1)fake::a(1).gettingIn=true;
        if(state==2)fake::a(1).sitting=false;
        request_vehicle_seat_change(1);
        CHECK(fake::seatCalls.empty());CHECK(fake::immediateClearPeds.empty());
        CHECK(seatForceLog("reason=player-not-confirmed-seated"));
    }
}
void seatForceFailureAndOwnershipTests(){
    using vehicle_seats_local::Stage;
    setup();fake::leaveFails=true;fake::forceWarpFails=true;request_vehicle_seat_change(1);
    CHECK(vehicle_seats_local::tx.stage==Stage::Vacating);CHECK(fake::a(3).flags[17]);
    CHECK(fake::forceCalls.size()==1);CHECK(fake::seatCalls.size()==1);
    seatFrame(999);CHECK(vehicle_seat_change_busy());CHECK(fake::forceCalls.size()==1);
    seatFrame(1);CHECK(!vehicle_seat_change_busy());seatsAt(0,1);CHECK(!fake::a(3).flags[17]);
    CHECK(seatForceLog("event=operation-timeout"));CHECK(seatForceLog("event=rollback-restored"));
    CHECK(seatForceLogCount("event=failed-or-rolled-back")==1);CHECK(fake::forceCalls.size()==1);
    // Cancellation cannot clear a newer task or prolong recovery.
    setup();fake::leaveFails=true;fake::forceWarpFails=true;request_vehicle_seat_change(1);
    fake::a(3).taskHash=55;fake::a(3).task=1;auto clears=fake::immediateClearPeds.size();
    cancel_vehicle_seat_change("reset");CHECK(!vehicle_seat_change_busy());
    CHECK(fake::a(3).taskHash==55);CHECK(fake::immediateClearPeds.size()==clears);CHECK(!fake::a(3).flags[17]);
    // Existing restrictions survive failed transactions too.
    setup();fake::a(3).flags[17]=true;fake::leaveFails=true;fake::forceWarpFails=true;
    request_vehicle_seat_change(1);seatFrame(1000);CHECK(fake::a(3).flags[17]);
    // Losing a registry entry releases only this module's restriction.
    setup();fake::leaveFails=true;fake::forceWarpFails=true;request_vehicle_seat_change(1);
    spawnedENTBodyguards={2};maintain_vehicle_seat_change();
    CHECK(!vehicle_seat_change_busy());CHECK(!fake::a(3).flags[17]);
    // A recycled handle is never written during cleanup.
    setup();fake::leaveFails=true;fake::forceWarpFails=true;request_vehicle_seat_change(1);
    fake::a(3).model=999;maintain_vehicle_seat_change();
    CHECK(!vehicle_seat_change_busy());CHECK(fake::a(3).flags[17]);
    CHECK(fake::immediateClearPeds.size()==2);
    // A character switch may make the same participant the player. Release
    // only its owned flag; never dispatch another exit/clear/insert on it.
    setup();fake::leaveFails=true;fake::forceWarpFails=true;request_vehicle_seat_change(1);
    fake::player=3;maintain_vehicle_seat_change();
    CHECK(!vehicle_seat_change_busy());CHECK(!fake::a(3).flags[17]);
    CHECK(fake::immediateClearPeds.size()==2);CHECK(fake::forceCalls.size()==1);
}
void seatForceThirdPartyTests(){
    setup();fake::a(4).seat=2;fake::leaveFails=true;
    fake::forceSeatIntruder=4;fake::forceIntruderSeat=1;
    request_vehicle_seat_change(1);
    CHECK(fake::a(4).seat==1);CHECK(fake::a(1).seat==0);CHECK(fake::a(3).car==0);
    CHECK(fake::seatCalls.size()==1);CHECK(!vehicle_seat_change_busy());CHECK(!fake::a(3).flags[17]);
    CHECK(seatForceLog("event=seat-changed"));CHECK(seatForceLog("event=rollback-target-seat-taken"));
    setup();fake::a(4).seat=2;fake::leaveFails=true;fake::intrudeOnPlayerMove=true;
    request_vehicle_seat_change(1);
    CHECK(fake::a(4).seat==0);CHECK(fake::a(1).seat==1);CHECK(fake::a(3).car==0);
    CHECK(fake::seatCalls.size()==2);CHECK(!vehicle_seat_change_busy());
    CHECK(seatForceLog("event=original-seat-taken"));CHECK(seatForceLog("event=rollback-original-seat-taken"));
    // A pending third-party entry also prevents insertion into an empty seat.
    setup();fake::leaveFails=true;fake::entering[{10,1}]=true;request_vehicle_seat_change(1);
    CHECK(vehicle_seat_change_busy());CHECK(fake::a(1).seat==0);CHECK(fake::seatCalls.size()==1);
    seatFrame(1000);CHECK(!vehicle_seat_change_busy());CHECK(fake::a(1).seat==0);
    CHECK(seatForceLog("event=rollback-target-seat-taken"));CHECK(!fake::a(3).flags[17]);
}
void seatForceDelayedAndRollbackTests(){
    using vehicle_seats_local::Stage;
    begin();fake::leaveFails=true;fake::enterDelay=2;request_vehicle_seat_change(1);
    fake::a(1).sitting=false;fake::a(3).sitting=false;
    for(int i=0;i<4;++i)seatFrame(100);
    seatsAt(1,0);CHECK(vehicle_seats_local::tx.stage==Stage::MovingNPC);
    CHECK(session.phase==Phase::Driving);CHECK(vehicle_seat_change_keeps_passenger(1,10));
    CHECK(fake::a(3).flags[17]);CHECK(fake::seatCalls.size()==3);
    fake::a(1).sitting=true;fake::a(3).sitting=true;seatFrame(1);
    CHECK(!vehicle_seat_change_busy());CHECK(session.phase==Phase::Driving);CHECK(fake::navCalls==1);
    CHECK(!fake::a(3).flags[17]);
    // Recovery cannot finish on occupancy before sitting, including raw-zero lag.
    begin();fake::leaveFails=true;fake::npcFailureSeat=0;request_vehicle_seat_change(1);
    CHECK(fake::a(1).seat==1);fake::a(1).sitting=false;seatFrame(1000);
    CHECK(vehicle_seats_local::tx.stage==Stage::Rollback);CHECK(fake::a(1).seat==0);
    CHECK(fake::a(3).car==0);CHECK(fake::a(3).flags[17]);CHECK(session.phase==Phase::Driving);
    fake::a(1).reportedCar=0;seatFrame(499);CHECK(vehicle_seat_change_busy());
    CHECK(vehicle_seat_change_keeps_passenger(1,10));CHECK(fake::seatCalls.size()==4);
    fake::a(1).reportedCar=10;fake::a(1).sitting=true;seatFrame(1);
    seatsAt(0,1);CHECK(!vehicle_seat_change_busy());CHECK(session.phase==Phase::Driving);
    CHECK(seatForceLog("event=rollback-restored"));CHECK(!fake::a(3).flags[17]);
    // Both delayed restore operations are dispatched once, within the rollback window.
    setup();fake::leaveFails=true;fake::npcFailureSeat=0;request_vehicle_seat_change(1);
    fake::enterDelay=2;seatFrame(1000);
    for(int i=0;i<4;++i)seatFrame(100);
    seatsAt(0,1);CHECK(!vehicle_seat_change_busy());CHECK(fake::seatCalls.size()==5);
    CHECK(seatForceLogCount("event=rollback-player-insert-issued")==1);
    CHECK(seatForceLogCount("event=rollback-npc-insert-issued")==1);
    // Independent 1000ms budgets survive unsigned game-timer wrap and cancellation.
    setup();fake::time=0xffffff00u;fake::leaveFails=true;fake::npcFailureSeat=0;
    request_vehicle_seat_change(1);fake::a(1).sitting=false;
    seatFrame(999);CHECK(vehicle_seats_local::tx.stage!=Stage::Rollback);
    seatFrame(1);CHECK(vehicle_seats_local::tx.stage==Stage::Rollback);
    auto rollbackAt=vehicle_seats_local::tx.rollbackAt;cancel_vehicle_seat_change("again");
    CHECK(vehicle_seats_local::tx.rollbackAt==rollbackAt);
    seatFrame(999);CHECK(vehicle_seat_change_busy());CHECK(fake::a(3).flags[17]);
    seatFrame(1);CHECK(!vehicle_seat_change_busy());CHECK(!fake::a(3).flags[17]);
    CHECK(seatForceLog("event=rollback-timeout"));CHECK(!seatForceLog("event=rollback-restored"));
}
void seatForceDiagnosticsTests(){
    setup();fake::leaveFails=true;fake::forceKeepRawVehicle=true;request_vehicle_seat_change(1);
    for(const char* field:{"request=","was_guard=","player_raw_vehicle=","npc_raw_vehicle=","npc_actual_seat=",
        "npc_transaction_seat=","npc_in_any_vehicle=","npc_sitting_in_any_vehicle=","npc_getting_into_vehicle=",
        "npc_sitting_in_vehicle=","npc_ride_state=","from_occupant=","to_occupant=","from_free=","to_free=",
        "from_available=","to_available=","npc_leave_task=","npc_any_task=","tasks_discarded=","exit_x="})
        CHECK(seatForceLog(field));
    CHECK(seatForceLogCount("event=force-clear-issued")==1);CHECK(seatForceLogCount("event=force-warp-issued")==1);
    CHECK(seatForceLog("event=npc-events-released"));CHECK(!seatForceLog("event=failed-or-rolled-back"));
}
void seatForceEdgeTests(){
    using vehicle_seats_local::Stage;
    // Both seats are ours while sitting flags lag across the normal deadline.
    begin();fake::leaveFails=true;request_vehicle_seat_change(1);
    // Start a second exchange whose insertions have delayed sitting evidence.
    fake::a(1).sitting=true;fake::a(3).sitting=true;fake::enterDelay=1;
    request_vehicle_seat_change(0);fake::a(1).sitting=false;fake::a(3).sitting=false;
    seatFrame(100);seatFrame(100);
    seatsAt(0,1);CHECK(vehicle_seats_local::tx.stage==Stage::MovingNPC);
    seatFrame(800);CHECK(vehicle_seats_local::tx.stage==Stage::Rollback);
    CHECK(vehicle_seat_change_busy());CHECK(fake::a(3).flags[17]);CHECK(session.phase==Phase::Driving);
    fake::a(1).sitting=true;fake::a(3).sitting=true;seatFrame(1);
    CHECK(!vehicle_seat_change_busy());CHECK(session.phase==Phase::Driving);CHECK(!fake::a(3).flags[17]);
    // An NPC which moves to another seat is not forced out a second time.
    setup();fake::leaveFails=true;fake::forceWarpDelay=1;request_vehicle_seat_change(1);
    seatEngineFrame();fake::a(3).car=10;fake::a(3).seat=2;maintain_vehicle_seat_change();
    CHECK(!vehicle_seat_change_busy());CHECK(fake::a(3).seat==2);CHECK(fake::forceCalls.size()==1);
    CHECK(seatForceLog("event=npc-moved-externally"));CHECK(!fake::a(3).flags[17]);
    // Invalid model geometry cannot produce a speculative coordinate warp.
    setup();fake::leaveFails=true;fake::modelBoxes[123]={{NAN,-2,-1},{1,2,1}};
    request_vehicle_seat_change(1);seatsAt(0,1);CHECK(!vehicle_seat_change_busy());CHECK(fake::forceCalls.empty());
    CHECK(seatForceLog("event=force-exit-invalid-geometry"));CHECK(!fake::a(3).flags[17]);
    // Never dispatch any force operation on a player/dead/invalid participant.
    for(int fault=0;fault<3;++fault){
        setup();if(fault==0)fake::a(3).otherPlayer=true;
        if(fault==1)fake::a(3).dead=true;if(fault==2)fake::a(3).exists=false;
        request_vehicle_seat_change(1);
        CHECK(fake::immediateClearPeds.empty());CHECK(fake::forceCalls.empty());
        CHECK(fake::a(1).seat==(fault==2?1:0));
    }
}
void seatForceAllTests(){
    seatForceSameFrameTests();seatForceDriverAndMovingTests();seatForceRideTests();
    seatForceFailureAndOwnershipTests();seatForceThirdPartyTests();
    seatForceDelayedAndRollbackTests();seatForceDiagnosticsTests();seatForceEdgeTests();
}
