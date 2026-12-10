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
    auto lines=host::diagnostics.size();for(int i=0;i<100;++i)frame();CHECK(host::diagnostics.size()==lines);
    host::controls[24]=false;for(int i=0;i<4;++i)frame();lines=host::diagnostics.size();
    for(int i=0;i<100;++i)frame();CHECK(host::diagnostics.size()==lines);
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
void ropeTraceAllTests(){ropeTraceCoverageTests();ropeTraceFaultTests();}
