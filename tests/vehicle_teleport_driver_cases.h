void gunDriverChoiceTests(){
    gunDriverPriorityReproTest();
    gunSetup();fake::a(5).car=0;fake::entering[{20,-1}]=true;gunStart();
    CHECK(fake::a(1).seat==0);CHECK(fake::leaveCalls==0);CHECK(gunHasLog("reason=passenger-free"));
    gunSetup();fake::a(5).car=0;fake::seats=1;fake::entering[{20,-1}]=true;gunStart();CHECK(fake::seatCalls.empty());
    for(int protectedDriver=0;protectedDriver<5;++protectedDriver){
        gunSetup();
        if(protectedDriver==1)fake::a(5).dying=true;
        if(protectedDriver==2)fake::a(5).ragdoll=true;
        if(protectedDriver==3){fake::a(5).otherPlayer=true;fake::a(5).dead=true;}
        if(protectedDriver==4){fake::a(5).ped=false;fake::a(5).dead=true;}
        gunStart();CHECK(fake::a(1).seat==0);CHECK(fake::a(5).car==20);CHECK(fake::a(5).seat==-1);CHECK(fake::leaveCalls==0);
    }
    gunSetup();gunFull();spawnedENTBodyguards={6};gunStart();CHECK(fake::a(1).seat==1);CHECK(fake::a(6).car==20);CHECK(fake::a(7).car==0);
    gunSetup();gunFull();spawnedENTBodyguards={6,7,8};gunStart();CHECK(fake::a(1).seat==0);CHECK(fake::a(6).car==0);
    gunSetup();fake::seats=1;fake::a(5).dead=true;gunStart();CHECK(fake::a(1).seat==-1);CHECK(fake::a(5).exists&&fake::a(5).dead);
}
void gunDeadDriverSuccessTests(){
    gunSetup();spawnedENTBodyguards={5};spawnedBodyguardsSecWeap={0};featureBodyguardDespawn=true;
    fake::a(5).dead=true;fake::leaveDelay=2;gunStart();cleanup_dead_guard_under_test(0);
    CHECK(releasedDeadGuards==0);CHECK(spawnedENTBodyguards.size()==1);
    gunFrame();gunFrame();CHECK(!vehicle_teleport_gun_busy());cleanup_dead_guard_under_test(0);
    CHECK(releasedDeadGuards==1);CHECK(spawnedENTBodyguards.empty());CHECK(fake::a(5).dead&&fake::a(5).exists);
    gunDeadDriverReproTest();
    for(int delay:{0,2})for(bool source:{false,true}){
        gunSetup(source);fake::a(5).dead=true;fake::a(5).reportedCar=20;fake::leaveDelay=delay;Hash model=fake::a(5).model;
        gunStart();if(delay){CHECK(vehicle_teleport_gun_busy());CHECK(vehicle_seat_change_reserves(5));CHECK(fake::a(1).car==(source?10:0));gunFrame(100);gunFrame(100);}
        CHECK(!vehicle_teleport_gun_busy());CHECK(fake::a(1).car==20);CHECK(fake::a(1).seat==-1);
        CHECK(fake::a(5).exists);CHECK(fake::a(5).dead);CHECK(fake::a(5).model==model);CHECK(fake::a(5).car==0);CHECK(fake::a(5).reportedCar==20);
        CHECK(fake::leaveCalls==1);CHECK(fake::seatCalls.size()==2);CHECK(fake::clears==0);
        CHECK(gunHasLog("event=dead-driver-leave-issued"));CHECK(gunHasLog("event=dead-driver-seat-released"));
    }
    gunSetup();fake::a(5).dead=true;fake::deadExitInside=true;gunStart();
    CHECK(fake::a(1).seat==0);CHECK(fake::a(5).dead&&fake::a(5).exists);CHECK(gunHasLog("event=dead-driver-passenger-fallback"));
}
void gunDeadDriverFallbackTests(){
    gunSetup();fake::a(5).dead=true;fake::deadLeaveFails=true;gunStart();fake::a(5).taskHash=55;fake::a(5).task=1;
    gunFrame(250);gunFrame(750);CHECK(fake::a(1).car==0);CHECK(fake::a(5).taskHash==55);CHECK(fake::clears==0);CHECK(fake::seatCalls.size()==1);
    for(bool full:{false,true}){
        gunSetup();if(full)gunFull();fake::a(5).dead=true;fake::deadLeaveFails=true;gunStart();
        CHECK(fake::leaveCalls==1);CHECK(fake::a(1).car==0);CHECK(vehicle_teleport_gun_busy());
        gunFrame(249);CHECK(fake::a(1).car==0);CHECK(fake::clears==0);
        gunFrame(1);CHECK(fake::a(1).car==20);CHECK(fake::a(1).seat==0);CHECK(!vehicle_teleport_gun_busy());
        CHECK(fake::a(5).car==20);CHECK(fake::a(5).dead);CHECK(fake::a(5).exists);CHECK(fake::clears==1);
        CHECK(fake::leaveCalls==(full?2:1));CHECK(gunHasLog("event=dead-driver-passenger-fallback"));
    }
    gunSetup();fake::a(5).dead=true;fake::deadLeaveFails=true;fake::leaveInactive=true;gunStart();
    CHECK(fake::a(1).seat==0);CHECK(fake::clears==0);CHECK(fake::leaveCalls==1);CHECK(!vehicle_teleport_gun_busy());
    gunSetup();fake::a(5).dead=true;fake::seats=1;fake::deadLeaveFails=true;gunStart();gunFrame(250);
    CHECK(fake::a(1).car==0);CHECK(fake::a(5).car==20);CHECK(!vehicle_teleport_gun_busy());CHECK(fake::seatCalls.size()==1);
    gunSetup();fake::a(5).dead=true;fake::deadLeaveFails=fake::deadClearFails=true;gunStart();gunFrame(250);gunFrame(749);
    CHECK(vehicle_teleport_gun_busy());CHECK(fake::a(1).car==0);CHECK(fake::clears==1);
    gunFrame(1);CHECK(!vehicle_teleport_gun_busy());CHECK(fake::seatCalls.size()==1);CHECK(fake::clears==1);CHECK(fake::leaveCalls==1);
    gunSetup();fake::a(5).dead=true;fake::a(5).taskHash=vehicle_teleport_local::LeaveTask;fake::a(5).task=1;gunStart();
    CHECK(fake::a(1).car==0);CHECK(fake::leaveCalls==0);CHECK(fake::clears==0);CHECK(!vehicle_teleport_gun_busy());
}
void gunDeadDriverInvalidationTests(){
    for(bool entering:{false,true}){
        gunSetup(true);fake::a(5).dead=true;fake::leaveDelay=2;gunStart();
        if(entering)fake::a(1).gettingIn=true;else fake::a(1).sitting=false;
        gunFrame(0);CHECK(!vehicle_teleport_gun_busy());CHECK(fake::a(1).car==10);CHECK(fake::a(1).seat==0);CHECK(fake::seatCalls.size()==1);
    }
    for(int fault=0;fault<7;++fault){
        gunSetup();fake::a(5).dead=true;fake::leaveDelay=10;gunStart();
        if(fault==0)fake::a(5).exists=false;
        if(fault==1)fake::a(5).model=789;
        if(fault==2)fake::a(5).dead=false;
        if(fault==3)fake::a(5).otherPlayer=true;
        if(fault==4)fake::a(20).exists=false;
        if(fault==5)fake::player=9;
        if(fault==6){fake::a(1).car=10;fake::a(1).seat=0;}
        gunFrame(0);CHECK(!vehicle_teleport_gun_busy());CHECK(fake::leaveCalls==1);CHECK(fake::seatCalls.size()==1);
    }
    for(bool pending:{false,true}){
        gunSetup();fake::a(5).dead=true;fake::leaveDelay=1;gunStart();seatEngineFrame();
        if(pending)fake::entering[{20,-1}]=true;
        else {fake::a(9).car=20;fake::a(9).seat=-1;}
        update_vehicle_teleport_gun();CHECK(fake::a(1).car==20);CHECK(fake::a(1).seat==0);CHECK(fake::a(5).car==0);
        if(!pending){CHECK(fake::a(9).car==20);CHECK(fake::a(9).seat==-1);}
        CHECK(fake::leaveCalls==1);CHECK(fake::a(5).dead&&fake::a(5).exists);
    }
    gunSetup();fake::a(5).dead=true;fake::leaveDelay=1;gunStart();seatEngineFrame();gunTarget(21);fake::a(5).car=21;fake::a(5).seat=0;
    update_vehicle_teleport_gun();CHECK(!vehicle_teleport_gun_busy());CHECK(fake::a(1).car==0);CHECK(fake::a(5).car==21);CHECK(fake::clears==0);
}
void gunDeadDriverCoordinationAndDeadlineTests(){
    begin();gunTarget();fake::a(5).car=20;fake::a(5).seat=-1;fake::a(5).dead=true;fake::enterDelay=1;gunStart();
    fake::a(1).sitting=false;gunFrame(0);fake::enterDelay=0;gunFrame(1000);
    CHECK(vehicle_teleport_gun_busy());CHECK(fake::a(1).car==10);CHECK(vehicle_seat_change_keeps_passenger(1,10));CHECK(fake::a(5).car==0);
    int calls=static_cast<int>(fake::seatCalls.size());gunFrame(999);CHECK(vehicle_teleport_gun_busy());CHECK(session.phase==Phase::Driving);
    fake::a(1).sitting=true;gunFrame(0);CHECK(!vehicle_teleport_gun_busy());CHECK(session.phase==Phase::Driving);
    CHECK(static_cast<int>(fake::seatCalls.size())==calls);CHECK(fake::a(5).dead&&fake::a(5).exists);CHECK(fake::stops==0);
    gunSetup();fake::a(5).dead=true;fake::legacyBusy=true;gunStart();CHECK(fake::leaveCalls==0);CHECK(fake::seatCalls.empty());
    begin();gunTarget();fake::a(5).car=20;fake::a(5).seat=-1;fake::a(5).dead=true;gunStart();
    CHECK(fake::a(1).seat==-1);CHECK(session.phase==Phase::Idle);CHECK(fake::navCalls==1);CHECK(fake::stops==1);CHECK(fake::a(5).dead);
    begin();gunTarget();fake::a(5).car=20;fake::a(5).seat=-1;fake::a(5).dead=true;fake::deadLeaveFails=true;fake::playerEnterFails=true;
    gunStart();gunFrame(250);gunFrame(750);CHECK(session.phase==Phase::Driving);CHECK(fake::stops==0);CHECK(fake::a(1).car==10);
    CHECK(fake::a(5).dead&&fake::a(5).exists);CHECK(!vehicle_teleport_gun_busy());
    gunSetup(true);fake::a(5).dead=true;fake::playerEnterFails=true;gunStart();gunFrame(1000);
    CHECK(fake::a(1).car==10);CHECK(fake::a(5).car==0);CHECK(fake::a(5).dead);CHECK(fake::seatCalls.size()==2);CHECK(!vehicle_teleport_gun_busy());
    for(bool wrap:{false,true}){
        gunSetup();if(wrap)fake::time=0xffffff00u;fake::a(5).dead=true;fake::deadLeaveFails=true;fake::enterDelay=20;gunStart();
        Tick started=vehicle_teleport_local::tx.started;gunFrame(999);CHECK(vehicle_teleport_gun_busy());CHECK(vehicle_teleport_local::tx.started==started);
        gunFrame(1);CHECK(!vehicle_teleport_gun_busy());CHECK(fake::time-started==1000);CHECK(fake::leaveCalls==1);
    }
}
void gunDriverAllTests(){gunDriverChoiceTests();gunDeadDriverSuccessTests();gunDeadDriverFallbackTests();gunDeadDriverInvalidationTests();gunDeadDriverCoordinationAndDeadlineTests();}
