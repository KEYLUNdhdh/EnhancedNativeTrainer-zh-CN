std::size_t inputTraceCount(){std::size_t n=0;for(const auto& line:host::diagnostics)if(line.find("stage=D01 ")!=std::string::npos||line.find("stage=D02 ")!=std::string::npos)++n;return n;}
bool traceHas(const std::string& text){for(const auto& line:host::diagnostics)if(line.find(text)!=std::string::npos)return true;return false;}
std::string traceField(const std::string& line,const std::string& key){
    auto start=line.find(key+'=');if(start==std::string::npos)return "";start+=key.size()+1;
    return line.substr(start,line.find(' ',start)-start);
}
std::map<std::string,std::string> unmatchedTrace(){
    std::map<std::string,std::string> calls;
    for(const auto& line:host::diagnostics){
        auto id=traceField(line,"call");
        if(traceField(line,"edge")=="PRE"){CHECK(!calls.count(id));calls[id]=line;}
        if(traceField(line,"edge")=="POST"){CHECK(calls.count(id)==1);CHECK(traceField(calls[id],"native")==traceField(line,"native"));calls.erase(id);}
    }
    return calls;
}
void ropeTraceCoverageTests(){
    setup();host::next={2,true,2,{1,10,0},2};host::controls[24]=true;
    frame();for(int i=0;i<5;++i)frame();
    for(int i=1;i<=9;++i){CHECK(traceHas("stage=D0"+std::to_string(i)+" edge=PRE"));CHECK(traceHas("stage=D0"+std::to_string(i)+" edge=POST"));}
    CHECK(traceHas("native=SHAPETEST::START_SHAPE_TEST_LOS_PROBE hash=0x7EE9F5D83DD4F90E"));
    CHECK(traceHas("native=WEAPON::GET_CURRENT_PED_WEAPON hash=0x3A87E44BB9A01D54"));
    CHECK(traceHas("result=1 weapon=1001"));CHECK(traceHas("feature=1 weapon=1001 player=1"));
    CHECK(traceHas("native=terminal-hit"));CHECK(traceHas("entity=2 position=1,10,0"));
    CHECK(!traceHas("entity=9999"));CHECK(!traceHas("position=nan"));CHECK(unmatchedTrace().empty());
    CHECK(host::ropesMade==0);CHECK(host::attachCalls==0);CHECK(host::lengthCalls==0);
    CHECK(rope_gun_local::hasPending);
    auto lines=inputTraceCount();for(int i=0;i<100;++i)frame();CHECK(inputTraceCount()==lines);
    host::controls[24]=false;for(int i=0;i<4;++i)frame();lines=inputTraceCount();
    for(int i=0;i<100;++i)frame();CHECK(inputTraceCount()==lines);
    // Another click has another attempt; the original pending request keeps its owner.
    shoot(0,{0,20,0});CHECK(traceHas("attempt=2"));CHECK(unmatchedTrace().empty());
    // A world hit has no entity-local conversion, while the first marker still draws.
    setup();shoot(0,{0,10,0});CHECK(!traceHas("stage=D07 edge=PRE"));CHECK(traceHas("stage=D08 edge=POST"));CHECK(traceHas("stage=D09 edge=POST"));
}
void ropeTraceFaultTests(){
    for(const auto& fault:std::vector<std::pair<std::string,std::string>>{
        {"GET_CURRENT_PED_WEAPON","D01"},{"GET_GAMEPLAY_CAM_COORD","D03"},
        {"START_SHAPE_TEST_LOS_PROBE","D04"},{"GET_SHAPE_TEST_RESULT","D05"},
        {"GET_ENTITY_TYPE","D06"},{"GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS","D07"},
        {"first-endpoint-save","D08"},{"DRAW_LINE","D09"}}){
        setup();host::throwNative=fault.first;host::controls[24]=true;host::next={0,true,2,{0,10,0},2};
        bool failed=false;try{frame();frame();}catch(const std::runtime_error&){failed=true;}
        CHECK(failed);CHECK(!host::diagnostics.empty());
        auto pending=unmatchedTrace();CHECK(!pending.empty());
        std::uint64_t newest=0;std::string last;
        for(const auto& entry:pending)if(std::stoull(entry.first)>newest){newest=std::stoull(entry.first);last=entry.second;}
        CHECK(traceField(last,"edge")=="PRE");CHECK(traceField(last,"stage")==fault.second);
        CHECK(traceField(last,"native").find(fault.first)!=std::string::npos);host::throwNative.clear();
    }
}
void ropeTraceLifecycleTests(){
    setup();pair(0,3);CHECK(unmatchedTrace().empty());
    for(const auto& name:{"CREATE_OBJECT_NO_OFFSET","ADD_ROPE","ATTACH_ENTITIES_TO_ROPE","ROPE_FORCE_LENGTH","GET_ROPE_VERTEX_COUNT"})CHECK(traceHas(std::string("native=")+(std::string(name)=="CREATE_OBJECT_NO_OFFSET"?"OBJECT::":"PHYSICS::")+name));
    CHECK(set_rope_gun_length(1));host::ents[3].position={20,30,0};frame();
    CHECK(traceHas("native=ENTITY::APPLY_FORCE_TO_ENTITY"));CHECK(unmatchedTrace().empty());
    set_rope_gun(false);CHECK(traceHas("native=PHYSICS::DELETE_ROPE"));CHECK(traceHas("native=ENTITY::DELETE_ENTITY"));CHECK(traceHas("pointed_handle="));CHECK(unmatchedTrace().empty());
    auto count=host::diagnostics.size();for(int i=0;i<20;++i)frame();CHECK(host::diagnostics.size()==count);
    for(const auto& name:{"CREATE_OBJECT_NO_OFFSET","ADD_ROPE","ATTACH_ENTITIES_TO_ROPE","ROPE_FORCE_LENGTH","GET_ROPE_VERTEX_COUNT"}){
        setup();shoot(0,{0,10,0});host::throwNative=name;
        bool caught=false;try{shoot(2,{0,20,0});}catch(const std::runtime_error&){caught=true;}
        CHECK(caught);auto pending=unmatchedTrace();CHECK(!pending.empty());
        bool matched=false;for(const auto& call:pending)if(call.second.find(std::string("::")+name+" ")!=std::string::npos)matched=true;CHECK(matched);host::throwNative.clear();
    }
    setup();pair(0,3);set_rope_gun_length(1);host::ents[3].position={20,30,0};host::throwNative="APPLY_FORCE_TO_ENTITY";
    bool caught=false;try{frame();}catch(const std::runtime_error&){caught=true;}CHECK(caught);CHECK(!unmatchedTrace().empty());host::throwNative.clear();
    for(const auto& name:{"DELETE_ROPE","DELETE_ENTITY"}){
        setup();pair(0,3);host::throwNative=name;caught=false;try{rope_gun_action(rope_gun::DeleteAll);}catch(const std::runtime_error&){caught=true;}CHECK(caught);CHECK(!unmatchedTrace().empty());host::throwNative.clear();
    }
}
void ropeTraceAllTests(){ropeTraceCoverageTests();ropeTraceFaultTests();ropeTraceLifecycleTests();}
