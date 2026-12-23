#define PRESENCE_TEST
#include "GTAVIPresence.cpp"
#include <winrt/Windows.Foundation.Collections.h>
#include <cassert>
#include "StandaloneTests.h"
#include <thread>
using namespace presence;
int main(){
    winrt::init_apartment();
    assert(!inGame());
    fixture::test();
    assert(!travel::district({})&&!travel::district({1,1,1,2000,2000}));
    assert(!travel::lookup(0));
    for(const auto& m:travel::models)assert(travel::lookup(m.key)==&m);
    for(auto pt:travel::points)assert(pt.area<std::size(travel::areas));
    travel::Trip trip{travel::lookup(0x370be17e0b6b7ed5ull),travel::district({1941,1154,0,0,0}),travel::Seat::driver};
    auto render=[](View v){
        return JsonObject::Parse(winrt::to_hstring(activity(1,123,v))).GetNamedObject(L"args").GetNamedObject(L"activity");
    };
    auto driving=render(view(Scene::vehicle,{0,story::Lead::jason,true},trip));
    {
        story::Info me{0,story::Lead::jason,false};
        auto solo=render(view(Scene::foot,me));
        assert(solo.GetNamedString(L"state")==L"On Foot | Playing as Jason");
        assert(solo.GetNamedObject(L"assets").GetNamedString(L"small_text")==L"Jason Duval");
        assert(!render(view(Scene::loading,me)).GetNamedObject(L"assets").HasKey(L"small_image"));
        assert(activity(1,123,view(Scene::playing,me),false).find("Playing as Jason")!=string::npos);
        auto lucia=render(view(Scene::foot,{0,story::Lead::lucia,false}));
        assert(lucia.GetNamedObject(L"assets").GetNamedString(L"small_image")==winrt::to_hstring(luciaBadge));
        assert(driving.GetNamedObject(L"assets").GetNamedString(L"small_text")==L"Jason with Lucia");
        auto chase=render(view(Scene::vehicle,me,trip,{3,true}));
        assert(chase.GetNamedString(L"state")==L"Sugoi | Ocean Beach");
        assert(chase.GetNamedString(L"details")==L"Police Pursuit \u2606\u2606\u2606");
        assert(view(Scene::vehicle,me,trip,{3,true})==view(Scene::vehicle,me,trip,{3,false}));
        auto pair=render(view(Scene::vehicle,{0,story::Lead::lucia,true},trip,{1,true}));
        assert(pair.GetNamedObject(L"assets").GetNamedString(L"small_text")==L"Lucia with Jason");
        assert(render(view(Scene::vehicle,me,trip,{3,false})).GetNamedString(L"state")==chase.GetNamedString(L"state"));
        assert(pair.GetNamedString(L"details")==L"Police Pursuit with Jason \u2606");
        assert(pair.GetNamedObject(L"assets").GetNamedString(L"small_image")==lucia.GetNamedObject(L"assets").GetNamedString(L"small_image"));
        assert(driving.GetNamedObject(L"assets").GetNamedString(L"small_image")==solo.GetNamedObject(L"assets").GetNamedString(L"small_image"));
        assert(render(view(Scene::foot,{0,story::Lead::jason,true})).GetNamedString(L"details")==L"Exploring with Lucia");
        assert(render(view(Scene::foot,{0,story::Lead::jason,true},{},{3})).GetNamedString(L"details")==L"Police Pursuit with Lucia \u2606\u2606\u2606");
        assert(render(view(Scene::foot,{0,story::Lead::jason,true},{},{},leisure::Action::pool)).GetNamedString(L"details")==L"Bar | Playing Pool");
        auto foot=render(view(Scene::foot,me,{nullptr,trip.area},{1,false}));
        assert(foot.GetNamedString(L"state")==L"On Foot | Ocean Beach");
        assert(foot.GetNamedString(L"details")==L"Police Pursuit \u2606");
        auto mission=render(view(Scene::vehicle,{2,story::Lead::lucia,false},trip,{2,true}));
        assert(mission.GetNamedString(L"state")==L"Sugoi | Ocean Beach");
        assert(mission.GetNamedString(L"details")==L"Chapter 1 | Prologue \u2606\u2606");
        for(auto scene:{Scene::loading,Scene::paused})
            assert(view(scene,me,trip,{3,true})==view(scene,me,trip));
        assert(view(Scene::vehicle,me,trip,{0,true})==view(Scene::vehicle,me,trip));
        assert(view(Scene::foot,me,trip,{7,true})==view(Scene::foot,me,trip));
        puts("PASS: Discord hollow stars, activity priority, pause and clearing");
    }
    assert(driving.GetNamedString(L"details")==L"Cruising with Lucia");
    assert(driving.GetNamedString(L"state")==L"Sugoi | Ocean Beach");
    {
        using namespace leisure;
        Tracker tracker;
        assert(tracker.sample(ambientGolf,{},false)==Action::none);
        assert(tracker.sample(pool|gym,{},false)==Action::none);
        assert(tracker.sample(race,{},false)==Action::none);
        assert(tracker.sample(golf,{},true)==Action::none);
        assert(tracker.sample(rob,{5,0x90064015},false)==Action::none);
        assert(tracker.sample(rob,{6,0x9006401D},false)==Action::none);
        tracker.sample(0,{5,0x90064015},false);
        assert(tracker.sample(0,{5,0x9006401D},false)==Action::robbery);
        assert(tracker.sample(0,{5,0xB006403C},false)==Action::robbery);
        assert(tracker.sample(0,{},false)==Action::none);
        for(auto flag:{golf,range,pool,gym,race}){
            auto a=tracker.sample(flag,{},flag==race);
            assert(a!=Action::none);
            auto v=view(flag==race?Scene::vehicle:Scene::foot,{}, {},{},a);
            assert(render(v).GetNamedString(L"details")==winrt::to_hstring(a==Action::race?"Competing in a Street Race":name(a)));
        }
        story::Info storyMission{2,story::Lead::jason,false};
        assert(render(view(Scene::foot,storyMission,{},{},Action::gym)).GetNamedString(L"details")==L"Gym | Working Out");
        assert(render(view(Scene::foot,storyMission,{},{},Action::robbery)).GetNamedString(L"details")==L"Robbing a Store");
        assert(render(view(Scene::foot,storyMission,{},{1},Action::robbery)).GetNamedString(L"details")==L"Robbing a Store \u2606");
        assert(render(view(Scene::paused,storyMission,trip,{1},Action::gym)).GetNamedString(L"state")==L"Ocean Beach | Playing as Jason");
        auto raceView=view(Scene::vehicle,storyMission,trip,{},Action::race);
        assert(render(raceView).GetNamedString(L"details")==L"Competing in a Street Race");
        assert(render(raceView).GetNamedString(L"state")==L"Sugoi | Ocean Beach");
        auto rangeView=view(Scene::foot,storyMission,{nullptr,trip.area},{},Action::range);
        assert(render(rangeView).GetNamedString(L"state")==L"Vice City | Playing as Jason");
        for(auto& l:layouts){
            auto action=l.flag==race?Action::race:l.flag==golf?Action::golf:Action::range;
            auto v=view(l.flag==race?Scene::vehicle:Scene::foot,storyMission,{}, {},action,&l);
            assert(v.layout==&l&&v.info.mission==0);
            auto card=render(v);
            if(l.flag==range){
                assert(card.GetNamedString(L"details")==winrt::to_hstring(string("Shooting Range | ")+l.label));
                assert(card.GetNamedString(L"state")==winrt::to_hstring(string(l.place)+" | Playing as Jason"));
            }
            if(l.flag==golf)assert(card.GetNamedString(L"state")==winrt::to_hstring(string(l.place)+" | Playing as Jason"));
            if(l.flag==race){
                std::string_view label=l.label;
                assert(card.GetNamedString(L"details")==winrt::to_hstring(
                    label=="Racing"||label=="Street Race"?"Competing in a Street Race":l.label));
            }
        }
        struct Frame {uint32_t site,role; bool expected;};
        constexpr Frame replay[]={
#include "RobberyReplay.inc"
        };
        Tracker replayTracker;
        std::unordered_set<uint32_t> seen;
        for(auto row:replay){
            auto result=replayTracker.sample(0,{row.site,row.role},false);
            assert((result==Action::robbery)==row.expected);
            if(result==Action::robbery){
                seen.insert(row.site);
                auto card=view(Scene::foot,{}, {},{2},result);
                assert(render(card).GetNamedString(L"details")==winrt::to_hstring(
                    string("Robbing a Store")+" "+police::stars(2)));
            }
        }
        assert(seen.size()==5);
        // Independent regression sequences. No known IDs or coordinates are
        // needed for detection. CF5C8196 is intentionally absent from Stores.h.
        struct Visit { uint32_t site; std::initializer_list<uint32_t> before, during; };
        const Visit extraVisits[]={
            {0xCF5C8196,{0x00060401,0x00064401,0x800EC411,0x800EC415,0x800EC615},
                         {0x900EC61D,0x900FC61D,0x900FD61D,0x900FD63C}},
            {0xF572CAB1,{0x00004010,0x0008C010,0x0008C011,0x8008C211,0x8008C215},
                         {0x8008C21D,0xA008C23C}},
            {0x7EC97CAF,{0x00000001,0x00004001,0x1000C001,0x1000C003,0x1008C003,
                         0x100CC003,0x100EC003,0x900EC013,0x900EC017,0x900EC217},
                         {0x900EC21F,0xB00EC23E}},
            {0x384188BE,{0x00060001,0x80064011,0x800EC011,0x800EC211,0x900EC211,0x900EC215},
                         {0x900EC234}}
        };
        unsigned missed=0;
        for(auto& v:extraVisits){
            Tracker tr;
            for(auto role:v.before)
                assert(tr.sample(0,{v.site,role},false)==Action::none);
            for(auto role:v.during){
                for(int repeat=0;repeat<4;++repeat){
                    auto action=tr.sample(0,{v.site,role},false);
                    if(action!=Action::robbery){
                        if(!repeat)printf("MISSED site=%08X role=%08X\n",v.site,role);
                        ++missed;continue;
                    }
                    auto live=view(Scene::foot,{0,story::Lead::lucia,false},{nullptr,trip.area},{},action);
                    assert(render(live).GetNamedString(L"details")==L"Robbing a Store");
                }
            }
            assert(tr.sample(0,{},false)==Action::none);
        }
        if(missed)return 2;
        puts("PASS: four additional visits including 17/1F/3E and late 34, generic Discord cards");
        // Vary both unrelated flags at every step, including across frames.
        for(uint32_t a=0;a<4;++a)for(uint32_t b=0;b<4;++b)for(uint32_t c=0;c<4;++c){
            Tracker variant;
            uint32_t start=0x8008C215|(a<<17), active=0x8008C21D|(b<<17), late=0xA008C23C|(c<<17);
            assert(variant.sample(0,{123,start},false)==Action::none);
            assert(variant.sample(0,{123,active},false)==Action::robbery);
            assert(variant.sample(0,{123,late},false)==Action::robbery);
            assert(variant.sample(0,{124,active},false)==Action::none);
            assert(variant.sample(0,{124,start},false)==Action::none);
            assert(variant.sample(0,{124,0x8008C211},false)==Action::none);
            assert(variant.sample(0,{124,active},false)==Action::none);
            assert(variant.sample(0,{124,start},false)==Action::none);
            assert(variant.sample(0,{},false)==Action::none);
            assert(variant.sample(0,{124,active},false)==Action::none);
        }
        puts("PASS: 64 synthetic flag combinations, site switch, interrupted sequence, exit");
        Tracker unknown;
        assert(unknown.sample(0,{42,0x800EC21D},false)==Action::none);
        assert(unknown.sample(0,{42,0x800EC215},false)==Action::none);
        assert(unknown.sample(0,{42,0x800EC21D},false)==Action::robbery);
        assert(unknown.sample(0,{43,0x900EC234},false)==Action::none);
        assert(unknown.sample(0,{42,0xA00EC23C},true)==Action::none);
        assert(unknown.sample(0,{42,0xA00EC23C},false)==Action::none);
        assert(unknown.sample(0,{42,0x15},false)==Action::none);
        assert(unknown.sample(0,{42,0x1d},false)==Action::none);
        assert(unknown.sample(0,{42,0x800EC215},false)==Action::none);
        assert(unknown.sample(0,{42,0x800EC211},false)==Action::none);
        assert(unknown.sample(0,{42,0x800EC21D},false)==Action::none);
        printf("PASS: replayed %zu transitions across 5 robbery sites, negative controls and unknown-site fallback\n",std::size(replay));
        auto hold=view(Scene::foot,{0,story::Lead::jason,true},{nullptr,trip.area},{2},Action::robbery);
        auto robberyCard=render(hold);
        assert(robberyCard.GetNamedString(L"details")==L"Robbing a Store \u2606\u2606");
        assert(robberyCard.GetNamedString(L"state")==L"Ocean Beach | With Lucia");
        hold.info.lead=story::Lead::lucia;hold.stars=0;
        assert(render(hold).GetNamedString(L"state")==L"Ocean Beach | With Jason");
        assert(render(view(Scene::vehicle,{},trip,{1},Action::race)).GetNamedString(L"details")==L"Competing in a Street Race \u2606");
        assert(render(view(Scene::foot,{}, {},{1},Action::range)).GetNamedString(L"details")==L"Shooting Range | Target Practice \u2606");
        for(auto e:story::entries)assert(e.chapter>=1&&e.chapter<=5);
        puts("PASS: generic robbery, companion, wanted activities and chapter numbers");
        travel::Model model{0,"Buffalo (2019)",travel::Kind::car};
        auto car=render(view(Scene::vehicle,{},{&model,trip.area}));
        assert(car.GetNamedString(L"state")==L"Buffalo | Ocean Beach");
        assert(car.GetNamedString(L"details")==L"Cruising through Vice City");
        puts("PASS: activities, site progression, ambiguity, priority, year removal and paused area");
    }
    {
        travel::Model heli{0,"Maverick",travel::Kind::air};
        travel::Area city{"Vice City",false,"Vice City"};
        for(auto lead:{story::Lead::jason,story::Lead::lucia}){
            auto player=lead==story::Lead::jason?"Jason":"Lucia";
            story::Info who{0,lead,false};
            auto flying=render(view(Scene::vehicle,who,{&heli,&city}));
            assert(flying.GetNamedString(L"details")==L"Aviation | Flying over Vice City");
            assert(flying.GetNamedString(L"state")==winrt::to_hstring(string("Maverick | Playing as ")+player));
            auto rangeCard=render(view(Scene::foot,who,{nullptr,trip.area},{},leisure::Action::range));
            assert(rangeCard.GetNamedString(L"details")==L"Shooting Range | Target Practice");
            assert(rangeCard.GetNamedString(L"state")==winrt::to_hstring(string("Vice City | Playing as ")+player));
            auto badge=flying.GetNamedObject(L"assets").GetNamedString(L"small_image");
            assert(badge==winrt::to_hstring(lead==story::Lead::jason?jasonBadge:luciaBadge));
        }
        puts("PASS: V2 artwork, player labels, flight and range layouts");
    }
    auto ambrosia=travel::district({-2787,4520,0,0,0});
    assert(ambrosia&&std::string_view(ambrosia->name)=="Ambrosia");
    assert(render(view(Scene::foot,{},{nullptr,ambrosia})).GetNamedString(L"state")==L"On Foot");
    assert(render(view(Scene::paused,{},trip)).GetNamedString(L"details")==L"Taking a Break");
    auto storyDrive=render(view(Scene::vehicle,{2,story::Lead::lucia,true},trip));
    assert(storyDrive.GetNamedString(L"details")==L"Chapter 1 | Prologue");
    assert(storyDrive.GetNamedString(L"state")==L"Sugoi | Ocean Beach");
    puts("PASS: vehicle names, seats, area, invalid location, radio-free layout and mission priority");
    assert(story::read(0)==story::Info{});
    using story::Lead;
    story::Flow held{TRUE,FALSE,FALSE,2};
    uint32_t nodes[]={0x8584206e,0x12345678};
    auto chosen=story::selectMission(held,nodes,2);
    assert(chosen>=2);
    auto mission=view(Scene::vehicle,{chosen,Lead::jason,true});
    auto a=JsonObject::Parse(winrt::to_hstring(activity(10,123,mission))).GetNamedObject(L"args").GetNamedObject(L"activity");
    assert(a.GetNamedString(L"details")==L"Chapter 1 | Gone Fishing");
    assert(a.GetNamedString(L"state")==L"Playing as Jason");
    assert(a.GetNamedObject(L"timestamps").GetNamedNumber(L"start")==123);
    assert(story::state({0,Lead::lucia,true})=="Playing as Lucia  |  With Jason");
    assert(story::state({0,Lead::jason,false})=="Playing as Jason");
    assert(story::state({0,Lead::unknown,true}).empty());
    assert(view(Scene::paused,mission.info).info.mission==0);
    assert(view(Scene::loading,mission.info).info==story::Info{});
    assert(render(view(Scene::foot,mission.info,{nullptr,trip.area})).GetNamedString(L"state")==L"On Foot | Ocean Beach");
    assert(render(view(Scene::foot,{},{nullptr,trip.area})).GetNamedString(L"details")==L"Exploring Vice City");
    assert(render(view(Scene::foot,{},{nullptr,ambrosia})).GetNamedString(L"details")==L"Exploring Ambrosia");
    assert(render(view(Scene::vehicle,{0,Lead::jason,true},trip,{3})).GetNamedString(L"details")==L"Police Pursuit with Lucia \u2606\u2606\u2606");
    assert(render(view(Scene::vehicle,{0,Lead::jason,true},trip,{3},leisure::Action::race)).GetNamedString(L"details")==L"Competing in a Street Race \u2606\u2606\u2606");
    assert(story::selectMission({1,1,0,2},nodes,2)==0);
    assert(story::selectMission({1,0,1,2},nodes,2)==0);
    nodes[1]=0x286e9662;
    assert(story::selectMission(held,nodes,2)==1);
    assert(story::title({1},"")=="Playing a Story Mission");
    assert(story::accompanying(true,false,false,4000));
    assert(!story::accompanying(false,false,false,1));
    assert(!story::accompanying(false,false,true,2000));
    assert(story::accompanying(false,true,false,400));
    for(uint16_t i=0;i<std::size(story::entries);++i){
        if(*story::entries[i].name)
            JsonObject::Parse(winrt::to_hstring(activity(10,123,{Scene::playing,{uint16_t(i+2),Lead::lucia,false}})));
    }
    puts("PASS: story titles, ambiguous nodes, free roam, lead, partner, missing game image");
    assert(session(nullptr,1,[]{return false;},[](bool){assert(false);})==Result::closed);
    Observer observe;
    assert(observe.classify(1,0,false)==Scene::loading);
    assert(observe.classify(900,100,false)==Scene::foot);
    assert(observe.classify(1500,300,true)==Scene::vehicle);
    assert(observe.classify(2400,400,true)==Scene::vehicle);
    assert(observe.classify(3500,500,true)==Scene::vehicle);
    assert(observe.classify(6600,500,true)==Scene::paused);
    assert(observe.classify(7400,700,false)==Scene::foot);
    for(int scenario=0;scenario<4;++scenario){
        auto name=LR"(\\.\pipe\gtavi-local-test-)"+std::to_wstring(GetCurrentProcessId());
        Handle server(CreateNamedPipeW(name.c_str(),PIPE_ACCESS_DUPLEX,PIPE_TYPE_BYTE|PIPE_REJECT_REMOTE_CLIENTS,1,8192,8192,1000,nullptr));
        assert(server.get()!=INVALID_HANDLE_VALUE);
        std::thread mock([&]{
            winrt::init_apartment();
            assert(ConnectNamedPipe(server.get(),nullptr)||GetLastError()==ERROR_PIPE_CONNECTED);
            auto receive=[&](DWORD op){
                Header h{};assert(readAll(server.get(),&h,sizeof h)&&h.code==op&&h.len<8192);
                string s(h.len,' ');assert(readAll(server.get(),s.data(),h.len));return s;
            };
            auto hello=JsonObject::Parse(winrt::to_hstring(receive(0)));
            assert(hello.GetNamedString(L"client_id")==L"1584087503290241176");
            if(scenario==1){assert(send(server.get(),1,R"({"evt":"ERROR"})"));return;}
            if(scenario==2){DisconnectNamedPipe(server.get());return;}
            assert(send(server.get(),3,"abc"));assert(receive(4)=="abc");
            assert(send(server.get(),1,R"({"evt":"READY"})"));
            auto obj=JsonObject::Parse(winrt::to_hstring(receive(1)));
            auto args=obj.GetNamedObject(L"args");
            assert(args.GetNamedNumber(L"pid")==GetCurrentProcessId());
            auto playing=args.GetNamedObject(L"activity");
            assert(playing.GetNamedString(L"name")==L"Grand Theft Auto VI");
            assert(playing.GetNamedString(L"details")==L"Exploring Leonida");
            assert(playing.GetNamedObject(L"assets").GetNamedString(L"large_image")==winrt::to_hstring(logo));
            assert(playing.GetNamedObject(L"timestamps").GetNamedNumber(L"start")==1700000000);
            if(scenario==3){
                assert(send(server.get(),1,R"({"evt":"ERROR","nonce":"gtavi-1"})"));
                assert(receive(1).find("\"assets\"")==string::npos);
            }else{
                assert(send(server.get(),1,R"({"cmd":"SET_ACTIVITY","evt":null,"nonce":"gtavi-1"})"));
                auto update=JsonObject::Parse(winrt::to_hstring(receive(1))).GetNamedObject(L"args").GetNamedObject(L"activity");
                assert(update.GetNamedString(L"details")==L"Cruising through Leonida");
                assert(update.GetNamedObject(L"timestamps").GetNamedNumber(L"start")==1700000000);
            }
            assert(send(server.get(),1,R"({"cmd":"SET_ACTIVITY","evt":null,"nonce":"gtavi-2"})"));
            assert(receive(1).find("\"activity\":null")!=string::npos);
        });
        Handle client(CreateFileW(name.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr));
        int accepted=0;
        auto result=session(client.get(),1700000000,[&]{return accepted<(scenario==0?2:1);},
            [&](bool art){assert(art==(scenario!=3));++accepted;},[&]{return accepted?Scene::vehicle:Scene::foot;});
        assert(accepted==(scenario==0?2:scenario==3?1:0));
        assert(result==(scenario==1?Result::rejected:scenario==2?Result::disconnected:Result::closed));
        mock.join();
    }
    puts("PASS: launch gate, ID, handshake, ping, PID, timer, activity changes, logo, title, fallback, exit, rejection, disconnect");
}



