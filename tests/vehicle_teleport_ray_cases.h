// Real production teleport entry point; only native host bindings are replaced.
void gunRayAcquisitionTests(){
    gunSetup();fake::aimSuccess=false;set_vehicle_teleport_gun(true);gunRelease();
    fake::camera={5,-10,30};fake::cameraRotation={0,0,0};
    fake::attack[24]=fake::justPressed[24]=true;update_vehicle_teleport_gun();fake::justPressed.clear();
    fake::camera={500,500,500};fake::cameraRotation={60,0,90};
    update_vehicle_teleport_gun();
    CHECK(fake::a(1).car==20);CHECK(fake::a(1).seat==0);
    CHECK(fake::aimReads==0);CHECK(fake::rayStarts==1);CHECK(fake::rayPolls==1);
    CHECK(same(fake::rayOrigin,{5,-10,30}));CHECK(same(fake::rayEnd,{5,1990,30}));
    CHECK(fake::rayFlags==511);CHECK(fake::rayOptions==0);CHECK(fake::rayExcluded==1);
}

bool gunHasLog(const std::string& text){for(const auto& entry:fake::logs)if(entry.find(text)!=std::string::npos)return true;return false;}
void gunRayDown(bool just=false,int control=-1){
    if(control<0)control=gunControl();fake::attack[control]=true;if(just)fake::justPressed[control]=true;
    update_vehicle_teleport_gun();fake::justPressed.clear();
}
void gunRayEnable(){set_vehicle_teleport_gun(true);gunRelease();}
void gunRayHitAndSnapshotTests(){
    for(int hit:{20,5,6}){
        gunSetup();if(hit!=20){fake::a(hit).car=20;fake::a(hit).seat=hit==5?-1:0;}fake::aim=hit;
        gunRayEnable();fake::rayPending=2;gunRayDown();
        CHECK(fake::rayStarts==1);CHECK(fake::rayPolls==0);CHECK(fake::seatCalls.empty());CHECK(!vehicle_teleport_gun_busy());
        gunTarget(21);fake::aim=21;fake::camera={90,90,90};fake::cameraRotation={0,0,90};
        for(int i=0;i<2;++i){update_vehicle_teleport_gun();CHECK(fake::seatCalls.empty());CHECK(!gunHasLog("hit_entity=9999"));}
        update_vehicle_teleport_gun();CHECK(fake::a(1).car==20);CHECK(fake::rayJobs.empty());CHECK(fake::aimReads==0);
        CHECK(gunHasLog("event=target-resolved"));CHECK(gunHasLog("target=20"));CHECK(gunHasLog("event=ray-hit"));
    }
    for(int collision=0;collision<5;++collision){
        gunSetup();gunRayEnable();gunRayDown();auto& job=fake::rayJobs.begin()->second;
        if(collision==0)job.entity=0; // Map collision wins even when free-aim would report a car behind it.
        if(collision==1){fake::a(30).car=0;fake::a(30).ped=false;job.entity=30;}
        if(collision==2){fake::a(6).car=0;fake::a(6).seat=-2;job.entity=6;}
        if(collision==3){fake::a(6).car=20;fake::a(6).seat=0;fake::a(6).sitting=false;job.entity=6;}
        if(collision==4)job.hit=false;
        update_vehicle_teleport_gun();CHECK(fake::seatCalls.empty());CHECK(fake::rayStarts==1);CHECK(fake::aimReads==0);
        CHECK(gunHasLog("event=target-rejected"));
    }
    // Both exact range and rotated/vertical directions use the press-time camera.
    gunSetup();gunRayEnable();fake::rayPosition={0,1990,30};gunRayDown();update_vehicle_teleport_gun();CHECK(fake::a(1).car==20);
    gunSetup();gunRayEnable();fake::rayPosition={0,1991,30};gunRayDown();update_vehicle_teleport_gun();
    CHECK(fake::seatCalls.empty());CHECK(gunHasLog("reason=hit-out-of-range"));
    for(bool vertical:{false,true}){
        gunSetup();gunRayEnable();fake::cameraRotation=vertical?Vector3{90,0,0}:Vector3{0,0,90};gunRayDown();
        CHECK(std::fabs(fake::rayEnd.x-fake::rayOrigin.x-(vertical?0.0f:-2000.0f))<0.01f);
        CHECK(std::fabs(fake::rayEnd.z-fake::rayOrigin.z-(vertical?2000.0f:0.0f))<0.01f);
        CHECK(std::fabs(fake::rayEnd.y-fake::rayOrigin.y)<0.01f);
        update_vehicle_teleport_gun();CHECK(fake::rayStarts==1);
    }
}
void gunRayLifetimeTests(){
    for(int fault=0;fault<10;++fault){
        gunSetup(true);gunRayEnable();fake::rayPending=3;gunRayDown();CHECK(fake::rayStarts==1);
        if(fault==0)fake::weapon=44;
        if(fault==1)set_vehicle_teleport_gun(false);
        if(fault==2)fake::player=9;
        if(fault==3)fake::a(1).model=321;
        if(fault==4)fake::a(1).dead=true;
        if(fault==5)fake::menu=true;
        if(fault==6){fake::a(1).car=0;fake::a(1).seat=-2;}
        if(fault==7){fake::a(3).car=0;fake::a(1).seat=1;}
        if(fault==8)fake::a(10).model=777;
        if(fault==9)cancel_vehicle_teleport_gun("test-cancel");
        update_vehicle_teleport_gun();CHECK(fake::seatCalls.empty());CHECK(fake::rayJobs.size()==1);
        // Returning to the original context must not revive a cancelled engine result.
        fake::weapon=999;fake::player=1;fake::a(1).model=123;fake::a(1).dead=false;fake::menu=false;
        fake::a(1).car=10;fake::a(1).seat=0;fake::a(10).model=123;featureVehicleTeleportGun=true;
        for(int i=0;i<6;++i)update_vehicle_teleport_gun();
        CHECK(fake::rayJobs.empty());CHECK(fake::seatCalls.empty());CHECK(fake::rayStarts==1);
        CHECK(gunHasLog("event=ray-cancelled"));CHECK(gunHasLog("event=ray-discarded"));
        gunRelease();fake::rayPending=0;gunRayDown();update_vehicle_teleport_gun();CHECK(fake::a(1).car==20);CHECK(fake::rayStarts==2);
    }
    // An expired query still consumes the single engine-query budget until terminal.
    for(bool wrap:{false,true}){
        gunSetup();if(wrap)fake::time=0xfffffff0u;gunRayEnable();fake::rayPending=6;gunRayDown();
        fake::time+=1999;update_vehicle_teleport_gun();CHECK(!gunHasLog("reason=query-timeout"));
        fake::time+=1;update_vehicle_teleport_gun();CHECK(gunHasLog("reason=query-timeout"));CHECK(fake::rayJobs.size()==1);
        gunRelease();gunRayDown();CHECK(fake::rayStarts==1);CHECK(fake::seatCalls.empty());
        for(int i=0;i<6;++i)update_vehicle_teleport_gun();
        CHECK(fake::rayJobs.empty());CHECK(fake::seatCalls.empty());CHECK(fake::rayStarts==1);
        gunRelease();fake::rayPending=0;gunRayDown();update_vehicle_teleport_gun();CHECK(fake::a(1).car==20);CHECK(fake::rayStarts==2);
    }
    gunSetup();gunRayEnable();fake::rayPending=1;gunRayDown();fake::time+=1999;
    update_vehicle_teleport_gun();update_vehicle_teleport_gun();CHECK(fake::a(1).car==20);CHECK(!gunHasLog("reason=query-timeout"));
}
void gunRayRetryAndInputTests(){
    for(int failure=0;failure<6;++failure){
        gunSetup();gunRayEnable();
        if(failure==0)fake::rayHit=false;
        if(failure==1)fake::rayStartFails=true;
        if(failure==2)fake::rayStatus=0;
        if(failure==3)fake::rayPosition={NAN,0,0};
        if(failure==4)fake::camera={NAN,0,0};
        if(failure==5)fake::cameraRotation={0,INFINITY,0};
        gunRayDown();update_vehicle_teleport_gun();CHECK(fake::seatCalls.empty());CHECK(fake::rayJobs.empty());
        int starts=fake::rayStarts;for(int i=0;i<5;++i)update_vehicle_teleport_gun();CHECK(fake::rayStarts==starts);
        gunRelease();fake::rayHit=true;fake::rayStartFails=false;fake::rayStatus=2;fake::rayPosition={0,100,30};fake::camera={0,-10,30};fake::cameraRotation={};
        gunRayDown();update_vehicle_teleport_gun(); // Held rising edge must work with JUST_PRESSED permanently false.
        CHECK(fake::a(1).car==20);CHECK(fake::rayStarts==starts+1);CHECK(fake::aimReads==0);
        CHECK(gunHasLog("event=input held=0"));CHECK(gunHasLog("event=input held=1 pressed=0 armed=1"));
    }
    // Consume presses while busy, including the exact frame a no-hit result completes.
    gunSetup();gunRayEnable();fake::rayHit=false;fake::rayPending=2;gunRayDown();
    gunRelease();fake::rayHit=true;gunRayDown();CHECK(fake::rayStarts==1);CHECK(fake::rayJobs.empty());
    CHECK(gunHasLog("reason=query-busy"));for(int i=0;i<3;++i)update_vehicle_teleport_gun();CHECK(fake::rayStarts==1);
    gunRelease();fake::rayPending=0;gunRayDown();update_vehicle_teleport_gun();CHECK(fake::a(1).car==20);CHECK(fake::rayStarts==2);
    for(int seat:{-2,-1,0})for(bool second:{false,true}){
        gunSetup(seat!=-2);if(seat==-1){fake::a(2).car=0;fake::a(1).seat=-1;}gunRayEnable();
        int control=seat==-2?(second?257:24):(seat==-1?(second?70:69):92);
        gunRayDown(false,control);CHECK(fake::seatCalls.empty());CHECK(fake::rayStarts==1);update_vehicle_teleport_gun();CHECK(fake::a(1).car==20);
    }
    // JUST_PRESSED-only very short taps remain supported.
    gunSetup();gunRayEnable();fake::justPressed[24]=true;update_vehicle_teleport_gun();fake::justPressed.clear();update_vehicle_teleport_gun();
    CHECK(fake::a(1).car==20);CHECK(fake::rayStarts==1);
}
void gunRayCoordinationAndLogTests(){
    begin();gunTarget();fake::rayHit=false;fake::rayPending=2;int nav=fake::navCalls;gunRayEnable();gunRayDown();
    CHECK(session.phase==Phase::Driving);CHECK(!vehicle_seat_change_busy());CHECK(!vehicle_seat_change_in_vehicle(20));
    for(int i=0;i<4;++i)gunFrame();CHECK(session.phase==Phase::Driving);CHECK(fake::stops==0);CHECK(fake::navCalls==nav);CHECK(fake::seatCalls.empty());
    gunSetup(true);gunRayEnable();fake::rayPending=5;gunRayDown();fake::leaveDelay=3;fake::forceWarpDelay=3;request_vehicle_seat_change(1);
    CHECK(vehicle_seat_change_busy());update_vehicle_teleport_gun();CHECK(gunHasLog("reason=seat-transaction-busy"));
    for(int i=0;i<8;++i)gunFrame();CHECK(fake::a(1).car==10);CHECK(fake::rayJobs.empty());CHECK(fake::rayStarts==1);
    gunSetup();gunRayEnable();fake::rayPending=2;gunRayDown();for(int i=0;i<6;++i)update_vehicle_teleport_gun();
    CHECK(gunHasLog("event=ray-start"));CHECK(gunHasLog("range=2000 flags=511"));CHECK(gunHasLog("event=ray-status"));
    CHECK(gunHasLog("status=1"));CHECK(gunHasLog("status=2"));CHECK(gunHasLog("hit_entity=20"));
    CHECK(gunHasLog("event=target-resolved"));CHECK(gunHasLog("event=target-accepted"));CHECK(gunHasLog("event=completed"));
    CHECK(!gunHasLog("hit_entity=9999"));
    // A held input and repeated pending status produce no frame-by-frame log flood.
    gunSetup();gunRayEnable();fake::rayPending=50;gunRayDown();update_vehicle_teleport_gun();int lines=static_cast<int>(fake::logs.size());
    for(int i=0;i<20;++i)update_vehicle_teleport_gun();CHECK(static_cast<int>(fake::logs.size())==lines);
}
void gunRayAllTests(){gunRayAcquisitionTests();gunRayHitAndSnapshotTests();gunRayLifetimeTests();gunRayRetryAndInputTests();gunRayCoordinationAndLogTests();}
