void gunV2IntegrationTests(){
    // Hybrid picking feeds the same driver-priority transaction, not a second
    // teleport implementation. The corpse remains the original dead entity.
    hybridSetup();fake::a(5).dead=true;hybridSelect();hybridFinish();
    CHECK(fake::a(1).car==20);CHECK(fake::a(1).seat==-1);CHECK(fake::a(5).exists&&fake::a(5).dead);CHECK(fake::a(5).car==0);
    CHECK(fake::poolReads==1);CHECK(fake::rayStarts==2);CHECK(fake::leaveCalls==1);CHECK(fake::seatCalls.size()==2);
    CHECK(gunHasLog("event=obb-verification-start"));CHECK(gunHasLog("event=dead-driver-seat-released"));
    hybridSetup();fake::a(5).dead=true;fake::deadLeaveFails=true;hybridSelect();hybridFinish();
    CHECK(vehicle_teleport_gun_busy());gunFrame(250);CHECK(fake::a(1).seat==0);CHECK(fake::a(5).car==20);CHECK(fake::a(5).dead);
    CHECK(fake::poolReads==1);CHECK(fake::rayStarts==2);CHECK(fake::leaveCalls==1);
    // A locked OBB target cannot be replaced because its seats are protected.
    hybridSetup();gunFull();for(int p:{6,7,8})fake::a(p).otherPlayer=true;
    gunTarget(21);fake::a(21).position={0,900,30};fake::vehiclePool={20,21};hybridSelect();hybridFinish();
    CHECK(fake::a(1).car==0);CHECK(fake::seatCalls.empty());CHECK(fake::poolReads==1);CHECK(fake::rayStarts==2);
    // Source car behind the camera is not hit by the ray, but is still tested
    // as potential occluding geometry. The existing P11 success handoff fires.
    begin();gunTarget();fake::a(10).position={0,-20,30};fake::a(20).position={0,500,30};
    fake::a(5).car=20;fake::a(5).seat=-1;fake::a(5).dead=true;fake::rayHit=false;fake::vehiclePool={10,20};gunStart();hybridFinish();
    CHECK(fake::a(1).seat==-1);CHECK(session.phase==Phase::Idle);CHECK(fake::stops==1);CHECK(fake::navCalls==1);CHECK(fake::a(5).dead);
    // Switching weapons during the corpse phase cancels only our leave once.
    hybridSetup();fake::a(5).dead=true;fake::leaveDelay=20;hybridSelect();hybridFinish();
    CHECK(vehicle_teleport_gun_busy());fake::weapon=44;update_vehicle_teleport_gun();
    CHECK(!vehicle_teleport_gun_busy());CHECK(fake::clears==1);CHECK(fake::seatQueue.empty());
    fake::weapon=999;hybridFinish();CHECK(fake::a(1).car==0);CHECK(fake::rayStarts==2);CHECK(fake::leaveCalls==1);
}
