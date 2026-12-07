// Included by the common fake host: all actions run production code.
void gunTarget(int v=20){fake::a(v).vehicle=true;fake::a(v).car=0;fake::a(v).model=456;}
// Legacy passenger-path cases explicitly keep a living driver. New driver
// priority cases remove it; this keeps those cases testing their original path.
void gunSetup(bool inCar=false){setup();gunTarget();fake::a(5).car=20;fake::a(5).seat=-1;if(!inCar){fake::a(1).car=0;fake::a(1).seat=-2;}}
void gunFull(){for(int i=-1;i<3;++i){fake::a(i+6).car=20;fake::a(i+6).seat=i;}}
int gunControl(){Vehicle v=fake::a(1).car;return !v ? INPUT_ATTACK : (fake::a(1).seat==-1 ? INPUT_VEH_ATTACK : INPUT_VEH_PASSENGER_ATTACK);}
void gunRelease(){fake::attack.clear();fake::justPressed.clear();update_vehicle_teleport_gun();update_vehicle_teleport_gun();}
void gunPress(){int c=gunControl(),before=fake::rayStarts;fake::attack[c]=true;fake::justPressed[c]=true;update_vehicle_teleport_gun();fake::justPressed.clear();if(fake::rayStarts!=before)update_vehicle_teleport_gun();}
void gunStart(){set_vehicle_teleport_gun(true);gunRelease();gunPress();}
void gunFrame(Tick delta=100){fake::time+=delta;seatEngineFrame();update_vehicle_teleport_gun();maintain_vehicle_seat_change();maintain_bodyguard_drive();}

void gunRollbackSittingTests(){
    // Both immediate/delayed restoration can report occupancy before sitting.
    // Test a free destination and an NPC displacement through the actual gun/P11 loop.
    for(int restoreDelay:{0,1})for(bool full:{false,true}) {
        begin();gunTarget();if(full)gunFull();fake::enterDelay=1;gunStart();fake::a(1).sitting=false;
        gunFrame();fake::enterDelay=restoreDelay;gunFrame(1000);
        Tick deadlineStart=vehicle_teleport_local::tx.rollbackAt;
        auto requestId=vehicle_teleport_local::tx.id;
        unsigned generation=session.taskGeneration;int nav=fake::navCalls;
        if(restoreDelay)gunFrame();
        CHECK(fake::a(1).car==10);CHECK(fake::a(1).seat==0);CHECK(!fake::a(1).sitting);
        CHECK(vehicle_teleport_gun_busy());CHECK(vehicle_seat_change_keeps_passenger(1,10));
        CHECK(session.phase==Phase::Driving);CHECK(fake::stops==0);
        int calls=static_cast<int>(fake::seatCalls.size());
        cancel_vehicle_teleport_gun("repeat-cancel-during-restore");
        gunFrame(999-(fake::time-deadlineStart));
        CHECK(vehicle_teleport_local::tx.id==requestId);CHECK(vehicle_teleport_local::tx.rollbackAt==deadlineStart);
        CHECK(vehicle_teleport_gun_busy());CHECK(vehicle_seat_change_keeps_passenger(1,10));
        CHECK(!vehicle_seat_change_keeps_passenger(1,20));CHECK(!vehicle_seat_change_keeps_passenger(3,10));
        CHECK(session.phase==Phase::Driving);CHECK(fake::stops==0);CHECK(fake::navCalls==nav);CHECK(session.taskGeneration==generation);
        CHECK(static_cast<int>(fake::seatCalls.size())==calls);if(full)CHECK(fake::a(6).car==0);
        fake::enterDelay=0;fake::a(1).sitting=true;gunFrame(0);
        CHECK(!vehicle_teleport_gun_busy());CHECK(!vehicle_seat_change_keeps_passenger(1,10));
        CHECK(session.phase==Phase::Driving);CHECK(fake::stops==0);CHECK(fake::navCalls==nav);CHECK(session.taskGeneration==generation);
        CHECK(fake::a(1).car==10);CHECK(fake::a(1).seat==0);CHECK(fake::a(1).sitting);
        CHECK(static_cast<int>(fake::seatCalls.size())==calls+(full ? 1 : 0));
        if(full){CHECK(fake::a(6).car==20);CHECK(fake::a(6).seat==0);}
    }
    // A sitting flag alone in the target car must not finish pending recovery.
    begin();gunTarget();fake::enterDelay=1;gunStart();fake::a(1).sitting=false;gunFrame();
    fake::enterDelay=3;gunFrame(1000);fake::a(1).sitting=true;
    for(int i=0;i<2;++i){gunFrame(10);CHECK(fake::a(1).car==20);CHECK(vehicle_teleport_gun_busy());CHECK(session.phase==Phase::Driving);}
    gunFrame(10);CHECK(fake::a(1).car==10);CHECK(fake::a(1).seat==0);CHECK(!vehicle_teleport_gun_busy());CHECK(session.phase==Phase::Driving);
    CHECK(fake::seatCalls.size()==2);CHECK(fake::stops==0);
    // Keep the original conflict exit if a third party takes the source seat
    // while the one-shot restore is still pending; never extend that ownership.
    begin();gunTarget();fake::enterDelay=1;gunStart();fake::a(1).sitting=false;gunFrame();
    fake::enterDelay=3;gunFrame(1000);fake::a(9).car=10;fake::a(9).seat=0;gunFrame(10);
    CHECK(!vehicle_teleport_gun_busy());CHECK(!vehicle_seat_change_keeps_passenger(1,10));CHECK(session.phase==Phase::Idle);
    CHECK(fake::a(9).seat==0);CHECK(fake::a(1).car==20);CHECK(fake::seatCalls.size()==2);
    gunFrame();gunFrame();CHECK(!vehicle_teleport_gun_busy());CHECK(fake::a(9).car==10);CHECK(fake::a(9).seat==0);CHECK(fake::seatCalls.size()==2);
    // Waiting for sitting never extends the 1000ms rollback window, even across timer wrap.
    setup();fake::time=0xfffff900u;start();tick();CHECK(session.phase==Phase::Driving);
    gunTarget();fake::enterDelay=1;gunStart();fake::a(1).sitting=false;
    gunFrame();fake::enterDelay=0;gunFrame(1000);Tick deadlineStart=vehicle_teleport_local::tx.rollbackAt;
    gunFrame(999);CHECK(vehicle_teleport_gun_busy());CHECK(session.phase==Phase::Driving);CHECK(fake::stops==0);
    CHECK(fake::a(1).car==10);CHECK(fake::a(1).seat==0);CHECK(!fake::a(1).sitting);
    gunFrame(1);CHECK(fake::time-deadlineStart==1000);CHECK(!vehicle_teleport_gun_busy());CHECK(!vehicle_seat_change_keeps_passenger(1,10));
    CHECK(session.phase==Phase::Idle);CHECK(fake::stops==1);CHECK(fake::seatCalls.size()==2);
    fake::a(1).sitting=true;gunFrame();CHECK(!vehicle_teleport_gun_busy());CHECK(session.phase==Phase::Idle);CHECK(fake::seatCalls.size()==2);
    // The retained transaction cannot hide invalid P11 ownership or real external moves.
    for(int fault=0;fault<6;++fault) {
        begin();gunTarget();fake::enterDelay=1;gunStart();fake::a(1).sitting=false;gunFrame();fake::enterDelay=0;gunFrame(1000);
        CHECK(vehicle_teleport_gun_busy());CHECK(session.phase==Phase::Driving);
        if(fault==0)fake::a(2).dead=true;
        if(fault==1)stop_b=true;
        if(fault==2)cancel_bodyguard_drive("manual-during-rollback");
        if(fault==3){gunTarget(21);fake::a(1).car=21;fake::a(1).seat=0;}
        if(fault==4)fake::player=9;
        if(fault==5)fake::a(10).exists=false;
        gunFrame();CHECK(session.phase==Phase::Idle);CHECK(fake::seatCalls.size()==2);
        if(fault>=3){CHECK(!vehicle_teleport_gun_busy());CHECK(!vehicle_seat_change_keeps_passenger(1,10));}
    }
}

void gunInputTests(){
    gunSetup();gunPress();CHECK(fake::seatCalls.empty());CHECK(fake::suppressed==0);
    gunSetup();set_vehicle_teleport_gun(true);fake::weapon=44;gunRelease();gunPress();CHECK(fake::seatCalls.empty());CHECK(fake::suppressed==0);
    gunSetup();set_vehicle_teleport_gun(true);fake::weaponAvailable=false;gunRelease();gunPress();CHECK(fake::seatCalls.empty());CHECK(fake::suppressed==0);
    gunSetup();fake::aimSuccess=false;fake::rayHit=false;gunStart();CHECK(fake::seatCalls.empty());CHECK(fake::suppressed==4);CHECK(fake::aimReads==0);
    for(int group=0;group<=2;++group)for(int c:{24,257,69,70,92,114,331,121})CHECK(fake::disabled[std::make_pair(group,c)]);
    fake::disabled[{0,331}]=false;suppress_vehicle_teleport_gun_fire();CHECK(fake::disabled[std::make_pair(0,331)]);CHECK(fake::aimReads==0);
    int messages=static_cast<int>(fake::messages.size());for(int i=0;i<6;++i)gunFrame();CHECK(static_cast<int>(fake::messages.size())==messages);
    set_vehicle_teleport_gun(false);int suppressed=fake::suppressed;gunFrame();CHECK(fake::suppressed==suppressed);
    gunSetup();fake::attack[24]=fake::justPressed[24]=true;set_vehicle_teleport_gun(true);update_vehicle_teleport_gun();
    fake::justPressed.clear();for(int i=0;i<4;++i)gunFrame();CHECK(fake::seatCalls.empty());gunRelease();gunPress();CHECK(fake::a(1).car==20);
    // Context changes never turn a held physical button into another request.
    gunTarget(21);fake::aim=21;fake::attack[92]=true;fake::justPressed[92]=true;gunFrame();fake::justPressed.clear();
    for(int i=0;i<4;++i)gunFrame();CHECK(fake::seatCalls.size()==1);gunRelease();gunPress();CHECK(fake::a(1).car==21);CHECK(fake::seatCalls.size()==2);
    gunSetup();set_vehicle_teleport_gun(true);gunRelease();fake::menu=true;gunPress();fake::menu=false;gunPress();CHECK(fake::seatCalls.empty());
    gunRelease();gunPress();CHECK(fake::a(1).car==20);
    gunSetup();set_vehicle_teleport_gun(true);gunRelease();fake::weapon=44;gunPress();fake::weapon=999;gunPress();CHECK(fake::seatCalls.empty());
    gunRelease();gunPress();CHECK(fake::a(1).car==20);
    gunSetup(true);fake::a(1).seat=-1;fake::a(2).car=0;set_vehicle_teleport_gun(true);gunRelease();
    fake::attack[24]=fake::justPressed[24]=true;update_vehicle_teleport_gun();CHECK(fake::seatCalls.empty()); // RT alias is not driver attack
    gunRelease();gunPress();CHECK(fake::a(1).car==20);
    // Both attack aliases work on foot; busy presses are discarded, including the completion frame.
    gunSetup();set_vehicle_teleport_gun(true);gunRelease();fake::attack[257]=fake::justPressed[257]=true;update_vehicle_teleport_gun();fake::justPressed.clear();update_vehicle_teleport_gun();CHECK(fake::a(1).car==20);
    gunSetup();fake::enterDelay=4;gunStart();gunRelease();gunTarget(21);fake::aim=21;gunPress();
    for(int i=0;i<6;++i)gunFrame();CHECK(fake::seatCalls.size()==1);CHECK(fake::a(1).car==20);CHECK(fake::aimReads==0);
}

void gunTargetAndSeatTests(){
    gunSetup();gunStart();CHECK(fake::a(1).car==20);CHECK(fake::a(1).seat==0);CHECK(fake::leaveCalls==0);CHECK(!vehicle_teleport_gun_busy());
    gunSetup(true);fake::a(6).car=20;fake::a(6).seat=0;fake::aim=6;gunStart();CHECK(fake::a(1).seat==1);CHECK(fake::a(6).seat==0);
    gunSetup();fake::a(5).car=20;fake::a(5).seat=-1;fake::aim=5;gunStart();CHECK(fake::a(1).seat==0);CHECK(fake::a(5).seat==-1);
    for(int fault=0;fault<6;++fault){
        gunSetup();fake::aim=6;fake::a(6).car=20;fake::a(6).seat=0;
        if(fault==0)fake::a(6).car=0;
        if(fault==1)fake::a(6).seat=99;
        if(fault==2)fake::a(6).exists=false;
        if(fault==3)fake::a(6).sitting=false;
        if(fault==4)fake::a(20).dead=true;
        if(fault==5)fake::aim=0;
        gunStart();CHECK(fake::seatCalls.empty());
    }
    gunSetup(true);fake::aim=10;gunStart();CHECK(fake::seatCalls.empty());CHECK(session.phase==Phase::Idle);
    gunSetup();gunFull();fake::a(8).car=0;gunStart();CHECK(fake::a(1).seat==2);CHECK(fake::leaveCalls==0);
    gunSetup();gunFull();fake::a(5).car=0;gunStart();CHECK(fake::a(1).seat==-1);CHECK(fake::leaveCalls==0);
    gunSetup();gunFull();spawnedENTBodyguards={6};gunStart();CHECK(fake::a(1).seat==1);CHECK(fake::a(7).car==0);CHECK(fake::a(6).seat==0);CHECK(fake::a(5).seat==-1);
    gunSetup();gunFull();spawnedENTBodyguards={6,7,8};gunStart();CHECK(fake::a(1).seat==0);CHECK(fake::a(6).car==0);CHECK(registered(6));
    gunSetup();gunFull();spawnedENTBodyguards.clear();gunStart();CHECK(fake::a(1).seat==0);CHECK(fake::seatCalls.size()==2);
    gunSetup();gunFull();fake::a(6).otherPlayer=true;fake::a(7).dead=true;gunStart();CHECK(fake::a(1).seat==2);CHECK(fake::a(6).car==20);CHECK(fake::a(7).car==20);
    gunSetup();gunFull();for(int p:{6,7,8})fake::a(p).otherPlayer=true;gunStart();CHECK(fake::seatCalls.empty());
    gunSetup();fake::a(5).car=0;fake::seats=1;gunStart();CHECK(fake::a(1).seat==-1);CHECK(fake::leaveCalls==0);
    gunSetup();fake::seats=1;fake::a(5).car=20;fake::a(5).seat=-1;gunStart();CHECK(fake::seatCalls.empty());
    gunSetup();fake::seats=0;gunStart();CHECK(fake::seatCalls.empty());
    gunSetup();fake::entering[{20,0}]=true;gunStart();CHECK(fake::a(1).seat==1);
    gunSetup();gunFull();fake::a(8).car=0;fake::entering[{20,2}]=true;gunStart();CHECK(fake::seatCalls.empty());
    gunSetup();fake::mission=true;fake::carModel=false;gunStart();CHECK(fake::a(1).car==20);CHECK(fake::navCalls==0);
}

void gunTransactionTests(){
    gunSetup(true);gunFull();fake::leaveDelay=2;fake::enterDelay=2;gunStart();
    CHECK(vehicle_seat_change_in_vehicle(10));CHECK(vehicle_seat_change_in_vehicle(20));CHECK(vehicle_seat_change_busy());CHECK(fake::a(1).car==10);
    gunTarget(21);fake::aim=21;for(int i=0;i<5;++i)gunFrame();
    CHECK(fake::a(1).car==20);CHECK(fake::a(6).car==0);CHECK(fake::seatCalls.size()==2);CHECK(!vehicle_seat_change_busy());
    CHECK(fake::a(2).seat==-1);CHECK(fake::navCalls==0);
    gunSetup(true);fake::a(1).sitting=false;gunStart();CHECK(fake::seatCalls.empty());
    gunSetup();fake::enterDelay=1;gunStart();fake::a(1).sitting=false;gunFrame();CHECK(vehicle_teleport_gun_busy());
    fake::a(1).sitting=true;gunFrame();CHECK(!vehicle_teleport_gun_busy());CHECK(fake::seatCalls.size()==1);
    gunSetup(true);gunFull();fake::leaveFails=true;gunStart();gunFrame(1000);CHECK(!vehicle_teleport_gun_busy());CHECK(fake::a(1).car==10);CHECK(fake::a(6).car==20);CHECK(fake::clears==1);
    gunSetup(true);gunFull();fake::playerEnterFails=true;gunStart();gunFrame(1000);CHECK(fake::a(1).car==10);CHECK(fake::a(6).car==20);CHECK(!vehicle_teleport_gun_busy());
    gunSetup();gunFull();fake::playerEnterFails=true;gunStart();gunFrame(1000);CHECK(fake::a(1).car==0);CHECK(fake::a(6).car==20);
    gunSetup(true);gunFull();fake::enterDelay=1;gunStart();fake::a(1).sitting=false;gunFrame();gunFrame(1000);
    CHECK(vehicle_teleport_gun_busy());gunFrame();CHECK(vehicle_teleport_gun_busy());
    fake::a(1).sitting=true;gunFrame();gunFrame();CHECK(fake::a(1).car==10);CHECK(fake::a(6).car==20);CHECK(!vehicle_teleport_gun_busy());
    // A third party takes the destination before the leave result is consumed.
    gunSetup();gunFull();fake::leaveDelay=1;gunStart();seatEngineFrame();fake::a(9).car=20;fake::a(9).seat=0;gunFrame();
    CHECK(fake::a(9).seat==0);CHECK(fake::a(1).car==0);CHECK(fake::seatCalls.size()==1);CHECK(!vehicle_teleport_gun_busy());
    // Original seat taken while player is half seated: never displace the newcomer.
    gunSetup(true);fake::enterDelay=1;gunStart();fake::a(1).sitting=false;gunFrame();fake::a(9).car=10;fake::a(9).seat=0;gunFrame(1000);
    CHECK(fake::a(9).seat==0);CHECK(fake::a(1).car==20);CHECK(fake::seatCalls.size()==1);CHECK(!vehicle_teleport_gun_busy());
    // The displaced NPC has moved or been retasked: recovery must not pull it back.
    for(int fault=0;fault<3;++fault){
        gunSetup();gunFull();fake::playerEnterFails=true;gunStart();
        if(fault==0)fake::a(6).position.x=10;
        if(fault==1){fake::a(6).taskHash=55;fake::a(6).task=1;}
        if(fault==2){gunTarget(21);fake::a(6).car=21;fake::a(6).seat=0;}
        gunFrame(1000);CHECK(fake::seatCalls.size()==2);CHECK(!vehicle_teleport_gun_busy());
    }
    // Cross-frame identity invalidation for every participant and both vehicles.
    for(int fault=0;fault<10;++fault){
        gunSetup(true);gunFull();spawnedENTBodyguards={6,7,8};fake::leaveDelay=20;gunStart();
        if(fault==0)fake::a(20).exists=false;
        if(fault==1)fake::a(20).model=789;
        if(fault==2)fake::a(10).exists=false;
        if(fault==3)fake::player=9;
        if(fault==4)fake::a(1).dead=true;
        if(fault==5)fake::a(1).model=789;
        if(fault==6)fake::a(6).dead=true;
        if(fault==7)fake::a(6).model=789;
        if(fault==8)spawnedENTBodyguards.clear();
        if(fault==9){fake::a(1).car=0;fake::a(1).seat=-2;}
        gunFrame();CHECK(!vehicle_teleport_gun_busy());CHECK(fake::seatCalls.size()==1);
    }
    gunSetup(true);gunFull();fake::playerEnterFails=true;gunStart();fake::npcFailureSeat=0;gunFrame(1000);CHECK(vehicle_teleport_gun_busy());
    gunFrame(1000);CHECK(!vehicle_teleport_gun_busy());int calls=static_cast<int>(fake::seatCalls.size());gunFrame();CHECK(static_cast<int>(fake::seatCalls.size())==calls);
    gunSetup();gunFull();fake::time=0xffffff00u;fake::leaveDelay=20;gunStart();gunFrame(1000);CHECK(!vehicle_teleport_gun_busy());CHECK(fake::seatQueue.empty());
    // Late SET_PED_INTO_VEHICLE effects cannot restart a controller or issue more natives.
    gunSetup();fake::enterDelay=25;gunStart();gunFrame(1000);gunFrame(1000);CHECK(!vehicle_teleport_gun_busy());
    calls=static_cast<int>(fake::seatCalls.size());for(int i=0;i<30;++i)gunFrame();CHECK(!vehicle_teleport_gun_busy());CHECK(static_cast<int>(fake::seatCalls.size())==calls);
}

void gunCoordinationTests(){
    VehicleGunToggle teleport(true),gravity(false);
    gunSetup();featureGravityGun=true;grav_entity=20;grav_target_locked=true;shown_gravitygun_message=true;
    CHECK(teleport.onConfirm());CHECK(featureVehicleTeleportGun);CHECK(!featureGravityGun);CHECK(!grav_target_locked);CHECK(grav_entity==0);CHECK(!shown_gravitygun_message);
    CHECK(gravity.onConfirm());CHECK(featureGravityGun);CHECK(!featureVehicleTeleportGun);
    featureVehicleTeleportGun=true;normalize_vehicle_gun_settings();CHECK(featureVehicleTeleportGun);CHECK(!featureGravityGun);CHECK(!vehicle_teleport_local::triggerArmed);
    gunSetup();gunFull();fake::leaveDelay=20;gunStart();gravity.onConfirm();CHECK(!vehicle_teleport_gun_busy());CHECK(fake::seatQueue.empty());CHECK(!featureVehicleTeleportGun);
    for(int mode=0;mode<5;++mode){
        gunSetup();gunFull();spawnedENTBodyguards={6,7,8};fake::leaveDelay=20;gunStart();CHECK(bodyguard_drive_controls(6));
        if(mode==0)set_vehicle_teleport_gun(false);
        if(mode==1)cancel_vehicle_seat_change("reset");
        if(mode==2)vehicle_seat_change_before_dismiss(6);
        if(mode==3){fake::weapon=1;gunFrame();}
        if(mode==4){featureVehicleTeleportGun=false;normalize_vehicle_gun_settings();}
        cancel_vehicle_teleport_gun("repeat");CHECK(!vehicle_teleport_gun_busy());CHECK(fake::leaveCalls==1);CHECK(fake::clears==1);CHECK(fake::seatQueue.empty());
    }
    gunSetup();gunFull();spawnedENTBodyguards={6,7,8};fake::leaveDelay=20;gunStart();vehicle_seat_change_before_dismiss(3);CHECK(vehicle_teleport_gun_busy());
    gunSetup(true);gunFull();fake::leaveDelay=20;gunStart();request_vehicle_seat_change(2);cycle_vehicle_seat();CHECK(fake::leaveCalls==1);CHECK(fake::seatCalls.size()==1);
    gunSetup(true);fake::leaveDelay=20;fake::forceWarpDelay=20;request_vehicle_seat_change(1);gunStart();CHECK(fake::seatCalls.size()==1);CHECK(!vehicle_teleport_gun_busy());
    gunSetup(true);fake::legacyBusy=true;gunStart();CHECK(fake::seatCalls.empty());
    begin();fake::a(1).car=0;fake::a(1).seat=-2;fake::aim=10;gunStart();CHECK(fake::seatCalls.empty());CHECK(fake::messages.back()=="Stop bodyguard driving first.");
    // P11 survives an unsuccessful request while the player is still in its source seat.
    begin();gunTarget();fake::playerEnterFails=true;int nav=fake::navCalls;gunStart();gunFrame(1000);
    CHECK(session.phase==Phase::Driving);CHECK(fake::navCalls==nav);CHECK(fake::stops==0);CHECK(fake::a(1).car==10);
    begin();gunTarget();fake::enterDelay=1;gunStart();fake::a(1).sitting=false;gunFrame();CHECK(session.phase==Phase::Driving);CHECK(vehicle_seat_change_keeps_passenger(1,10));
    fake::a(1).sitting=true;gunFrame();CHECK(session.phase==Phase::Idle);CHECK(fake::stops==1);CHECK(fake::a(2).car==10);CHECK(fake::a(1).car==20);CHECK(fake::navCalls==1);
    // Source sitting transient is tolerated, but not driver invalidation or manual cancellation.
    begin();gunTarget();fake::enterDelay=5;gunStart();fake::a(1).sitting=false;gunFrame();CHECK(session.phase==Phase::Driving);
    fake::a(2).dead=true;gunFrame();CHECK(session.phase==Phase::Idle);
    begin();gunTarget();fake::enterDelay=5;gunStart();cancel_bodyguard_drive("manual");gunFrame();CHECK(session.phase==Phase::Idle);CHECK(fake::navCalls==1);
    begin();gunTarget();fake::enterDelay=5;gunStart();fake::a(1).car=11;fake::a(1).seat=0;gunFrame();CHECK(session.phase==Phase::Idle);CHECK(!vehicle_teleport_gun_busy());
    begin();gunTarget();fake::enterDelay=5;gunStart();stop_b=true;gunFrame();CHECK(session.phase==Phase::Idle);
}
