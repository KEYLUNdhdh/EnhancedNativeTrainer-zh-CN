// Exercise the production update loop with physical mouse and PAD state split.
void gunMouseContext(int seat){
    gunSetup(seat!=-2);
    if(seat==-1){fake::a(2).car=0;fake::a(1).seat=-1;}
    if(seat>=0){if(seat==1)fake::a(3).car=0;fake::a(1).seat=seat;}
    fake::keyboard=true;fake::rayHit=false;set_vehicle_teleport_gun(true);
}
void gunMouseRightAimRepro(){
    gunMouseContext(-1);fake::mouseRight=true;fake::attack[70]=true;
    update_vehicle_teleport_gun();update_vehicle_teleport_gun();
    fake::mouseLeft=true;fake::attack[69]=true;fake::justPressed[69]=true;
    update_vehicle_teleport_gun();fake::justPressed.clear();
    CHECK(fake::rayStarts==1);
    update_vehicle_teleport_gun(); // Drain a miss without changing the source seat.
    fake::mouseLeft=false;fake::attack[69]=false;update_vehicle_teleport_gun();
    fake::mouseLeft=true;fake::attack[69]=true;fake::justPressed[69]=true;
    update_vehicle_teleport_gun();fake::justPressed.clear();
    CHECK(fake::rayStarts==2);
}
void gunMouseConsistencyTests(){
    for(int seat:{-2,-1,0,1}){
        gunMouseContext(seat);fake::mouseRight=true;
        // Even a stuck/remapped native attack must not own the mouse latch.
        fake::attack[24]=fake::attack[257]=fake::attack[69]=fake::attack[70]=fake::attack[92]=true;
        update_vehicle_teleport_gun();update_vehicle_teleport_gun();
        CHECK(fake::rayStarts==0);
        for(int click=1;click<=3;++click){
            fake::mouseLeft=true;update_vehicle_teleport_gun();
            CHECK(fake::rayStarts==click);
            for(int frame=0;frame<5;++frame)update_vehicle_teleport_gun();
            CHECK(fake::rayStarts==click);CHECK(fake::rayJobs.empty());
            fake::mouseLeft=false;update_vehicle_teleport_gun();
            CHECK(vehicle_teleport_local::triggerArmed);
        }
        CHECK(gunHasLog("input_device=keyboard-mouse focused=1 mouse_left=1 mouse_left_pressed=1 mouse_right=1"));
        CHECK(gunHasLog("armed_after=0 trigger=1 input_gate=ready"));
        CHECK(gunHasLog("first_held_groups=7"));CHECK(gunHasLog("second_held_groups=7"));
        // No artificial edge from Win32's unreliable low bit, or PAD JUST_PRESSED.
        fake::mouseLowBits=1;fake::justPressed[gunControl()]=true;
        update_vehicle_teleport_gun();CHECK(fake::rayStarts==3);
    }
    gunMouseContext(-1);update_vehicle_teleport_gun();update_vehicle_teleport_gun();
    fake::mouseLeft=true;update_vehicle_teleport_gun();update_vehicle_teleport_gun();update_vehicle_teleport_gun();
    int lines=static_cast<int>(fake::logs.size());
    for(int i=0;i<20;++i)update_vehicle_teleport_gun();
    CHECK(fake::rayStarts==1);CHECK(static_cast<int>(fake::logs.size())==lines);
}
void gunMouseContextProtectionTests(){
    // A held mouse across activation, focus/menu return, weapon changes, device
    // changes or ride transitions must be released before another query.
    for(int fault=0;fault<9;++fault){
        gunMouseContext(-1);update_vehicle_teleport_gun();update_vehicle_teleport_gun();
        if(fault==0)fake::foreground=false;
        if(fault==1)fake::foreignProcess=true;
        if(fault==2)fake::menu=true;
        if(fault==3)fake::weapon=44;
        if(fault==4)set_vehicle_teleport_gun(false);
        if(fault==5)fake::a(1).sitting=false;
        if(fault==6){fake::a(1).car=0;fake::a(1).seat=-2;}
        if(fault==7)fake::keyboard=false;
        if(fault==8)set_vehicle_teleport_gun(true);
        fake::mouseLeft=true;update_vehicle_teleport_gun();CHECK(fake::rayStarts==0);
        fake::foreground=true;fake::foreignProcess=fake::menu=false;fake::weapon=999;
        fake::a(1).car=10;fake::a(1).seat=-1;fake::a(1).sitting=true;fake::keyboard=true;featureVehicleTeleportGun=true;
        update_vehicle_teleport_gun();update_vehicle_teleport_gun();CHECK(fake::rayStarts==0);
        fake::mouseLeft=false;update_vehicle_teleport_gun();
        fake::mouseLeft=true;update_vehicle_teleport_gun();CHECK(fake::rayStarts==1);
    }
    // Alt-tab cancels and drains a pending query; focus return cannot revive it.
    gunMouseContext(-1);fake::rayPending=3;update_vehicle_teleport_gun();update_vehicle_teleport_gun();
    fake::mouseLeft=true;update_vehicle_teleport_gun();CHECK(fake::rayStarts==1);
    fake::foreground=false;update_vehicle_teleport_gun();CHECK(gunHasLog("reason=window-unfocused"));
    fake::foreground=true;for(int i=0;i<6;++i)update_vehicle_teleport_gun();
    CHECK(fake::rayJobs.empty());CHECK(fake::rayStarts==1);CHECK(fake::seatCalls.empty());
}
void gunMouseBusyTests(){
    // Snapshot query busy before polling: a click on its completion frame is
    // consumed, and keeping LMB held afterwards never queues a new request.
    gunMouseContext(-1);fake::rayPending=1;update_vehicle_teleport_gun();update_vehicle_teleport_gun();
    fake::mouseLeft=true;update_vehicle_teleport_gun();
    fake::mouseLeft=false;update_vehicle_teleport_gun();
    fake::mouseLeft=true;update_vehicle_teleport_gun();CHECK(fake::rayStarts==1);CHECK(fake::rayJobs.empty());
    CHECK(gunHasLog("input_gate=query-busy"));
    for(int i=0;i<6;++i)update_vehicle_teleport_gun();CHECK(fake::rayStarts==1);
    fake::mouseLeft=false;update_vehicle_teleport_gun();
    fake::mouseLeft=true;update_vehicle_teleport_gun();CHECK(fake::rayStarts==2);
    // The shared seat owner also consumes an edge instead of queuing it.
    gunMouseContext(0);update_vehicle_teleport_gun();update_vehicle_teleport_gun();
    fake::leaveDelay=fake::forceWarpDelay=5;request_vehicle_seat_change(1);CHECK(vehicle_seat_change_busy());
    fake::mouseLeft=true;update_vehicle_teleport_gun();CHECK(fake::rayStarts==0);
    CHECK(gunHasLog("input_gate=seat-busy"));
    cancel_vehicle_seat_change("test-busy-ended");
    for(int i=0;i<6;++i)gunFrame();CHECK(!vehicle_seat_change_busy());CHECK(fake::rayStarts==0);
    fake::mouseLeft=false;update_vehicle_teleport_gun();
    fake::mouseLeft=true;update_vehicle_teleport_gun();CHECK(fake::rayStarts==1);
}
void gunControllerDeviceTests(){
    // Existing controller mappings stay independent of physical mouse state.
    for(int seat:{-2,-1,0})for(bool second:{false,true}){
        gunMouseContext(seat);fake::keyboard=false;fake::mouseLeft=fake::mouseRight=true;
        update_vehicle_teleport_gun();update_vehicle_teleport_gun();CHECK(fake::rayStarts==0);
        int control=seat==-2?(second?257:24):(seat==-1?(second?70:69):92);
        gunRayDown(false,control);CHECK(fake::rayStarts==1);update_vehicle_teleport_gun();
        gunRelease();gunRayDown(false,control);CHECK(fake::rayStarts==2);
        CHECK(gunHasLog("input_device=controller"));
    }
    // Switching to a held controller input also requires its own release.
    gunMouseContext(-1);update_vehicle_teleport_gun();update_vehicle_teleport_gun();
    fake::keyboard=false;fake::attack[69]=true;
    update_vehicle_teleport_gun();update_vehicle_teleport_gun();CHECK(fake::rayStarts==0);
    gunRelease();gunRayDown();CHECK(fake::rayStarts==1);
}
void gunPhysicalInputAllTests(){
    gunMouseRightAimRepro();gunMouseConsistencyTests();gunMouseContextProtectionTests();gunMouseBusyTests();gunControllerDeviceTests();
}
