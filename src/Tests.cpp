#define PRESENCE_TEST
#include "Presence.cpp"
#include <cassert>
#include "StandaloneTests.h"
#include <thread>
using namespace presence;
int main(){
    winrt::init_apartment();
    assert(!inGame());
    fixture::test();
    assert(story::read(0)==story::Info{});
    using story::Lead;
    story::Flow held{TRUE,FALSE,FALSE,2};
    uint32_t nodes[]={0x8584206e,0x12345678};
    auto chosen=story::selectMission(held,nodes,2);
    assert(chosen>=2);
    auto mission=view(Scene::vehicle,{chosen,Lead::jason,true});
    auto a=JsonObject::Parse(winrt::to_hstring(activity(10,123,mission))).GetNamedObject(L"args").GetNamedObject(L"activity");
    assert(a.GetNamedString(L"details")==L"Mission: Gone Fishing");
    assert(a.GetNamedString(L"state")==L"Playing as Jason  |  With Lucia");
    assert(a.GetNamedObject(L"timestamps").GetNamedNumber(L"start")==123);
    assert(story::state({0,Lead::lucia,true})=="Playing as Lucia  |  With Jason");
    assert(story::state({0,Lead::jason,false})=="Playing as Jason");
    assert(story::state({0,Lead::unknown,true}).empty());
    assert(view(Scene::paused,mission.info).info.mission==0);
    assert(view(Scene::loading,mission.info).info==story::Info{});
    assert(view(Scene::foot,mission.info)==mission);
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
    assert(observe.classify(1,0,false,false,0)==Scene::loading);
    assert(observe.classify(900,100,false,true,0)==Scene::foot);
    assert(observe.classify(1500,300,true,false,0)==Scene::vehicle);
    assert(observe.classify(2400,400,true,true,0)==Scene::radio);
    assert(observe.classify(3500,500,true,true,0xf60cf1ea)==Scene::spotify);
    assert(observe.classify(6600,500,true,true,0)==Scene::paused);
    assert(observe.classify(7400,700,false,false,0)==Scene::foot);
    for(int scenario=0;scenario<4;++scenario){
        auto name=LR"(\\.\pipe\reco-local-test-)"+std::to_wstring(GetCurrentProcessId());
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
            assert(playing.GetNamedString(L"details")==L"Exploring Leonida on foot");
            assert(playing.GetNamedObject(L"assets").GetNamedString(L"large_image")==winrt::to_hstring(logo));
            assert(playing.GetNamedObject(L"timestamps").GetNamedNumber(L"start")==1700000000);
            if(scenario==3){
                assert(send(server.get(),1,R"({"evt":"ERROR","nonce":"reco-1"})"));
                assert(receive(1).find("\"assets\"")==string::npos);
            }else{
                assert(send(server.get(),1,R"({"cmd":"SET_ACTIVITY","evt":null,"nonce":"reco-1"})"));
                auto update=JsonObject::Parse(winrt::to_hstring(receive(1))).GetNamedObject(L"args").GetNamedObject(L"activity");
                assert(update.GetNamedString(L"details")==L"Listening to Spotify in the car");
                assert(update.GetNamedObject(L"timestamps").GetNamedNumber(L"start")==1700000000);
            }
            assert(send(server.get(),1,R"({"cmd":"SET_ACTIVITY","evt":null,"nonce":"reco-2"})"));
            assert(receive(1).find("\"activity\":null")!=string::npos);
        });
        Handle client(CreateFileW(name.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr));
        int accepted=0;
        auto result=session(client.get(),1700000000,[&]{return accepted<(scenario==0?2:1);},
            [&](bool art){assert(art==(scenario!=3));++accepted;},[&]{return accepted?Scene::spotify:Scene::foot;});
        assert(accepted==(scenario==0?2:scenario==3?1:0));
        assert(result==(scenario==1?Result::rejected:scenario==2?Result::disconnected:Result::closed));
        mock.join();
    }
    puts("PASS: launch gate, ID, handshake, ping, PID, timer, activity changes, logo, title, fallback, exit, rejection, disconnect");
}



