// GTAVI Presence - game-scoped Discord IPC client
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <string>
#include <algorithm>
#include <ctime>
#include <cstdio>
#include <memory>
#include <mutex>
#include <fstream>
#include "Updater.h"
#include "Story.h"
#include "Travel.h"
#include "Police.h"
#include "Activities.h"
#pragma comment(lib,"windowsapp.lib")

namespace presence {
using namespace winrt::Windows::Data::Json;
using std::string;

struct Close { void operator()(HANDLE h) const {CloseHandle(h);} };
using Handle = std::unique_ptr<void,Close>;
// Called on the IPC worker only. LMB runs the game as its main executable.
// Other launchers load a separate game module, sometimes after this ASI.
uintptr_t gameBase(){
    static thread_local uintptr_t cached{};
    if(story::supported(cached))return cached;
    cached=0;
    auto mainImage=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if(story::supported(mainImage))return cached=mainImage;
    std::vector<HMODULE> modules(256);
    DWORD needed{};
    for(;;){
        auto bytes=static_cast<DWORD>(modules.size()*sizeof(HMODULE));
        if(!K32EnumProcessModules(GetCurrentProcess(),modules.data(),bytes,&needed))return 0;
        if(needed<=bytes)break;
        modules.resize(needed/sizeof(HMODULE)+32);
    }
    for(size_t i=0;i<needed/sizeof(HMODULE);++i){
        auto base=reinterpret_cast<uintptr_t>(modules[i]);
        if(story::supported(base))return cached=base;
    }
    return 0;
}
bool inGame(){return gameBase()!=0;}
// Public Discord application ID shared by all installations. No user credentials.
constexpr char appId[] = "1584087503290241176";
void report(const char* msg) {
    OutputDebugStringA("GTAVI Presence | ");
    OutputDebugStringA(msg);
    OutputDebugStringA("\n");
}
struct Header {DWORD code, len;};
static_assert(sizeof(Header)==8);
bool send(HANDLE h,DWORD op,const string& data) {
    Header head{op,static_cast<DWORD>(data.size())};
    string bytes(reinterpret_cast<const char*>(&head),sizeof head);
    bytes+=data;
    DWORD n{};
    return WriteFile(h,bytes.data(),static_cast<DWORD>(bytes.size()),&n,nullptr) && n==bytes.size();
}
bool readAll(HANDLE h,void* data,DWORD len) {
    auto p=static_cast<char*>(data);
    while(len) {
        DWORD n{};
        if(!ReadFile(h,p,len,&n,nullptr)||!n)return false;
        p+=n; len-=n;
    }
    return true;
}
enum class Scene { loading, paused, foot, vehicle, playing };
constexpr auto logo="https://www.rockstargames.com/VI/_next/static/media/logo_vi.13u0vs8.9roug.png";
const char* description(Scene s) {
    switch(s){
        case Scene::loading:return "Loading into Leonida";
        case Scene::paused:return "Taking a Break";
        case Scene::foot:return "Exploring Leonida";
        case Scene::vehicle:return "Cruising through Leonida";
        default:return "Playing on PC";
    }
}
// Read only the current game's local status. A missing field is not a zero value.
template<class T> bool sample(uintptr_t address,T& result){
    SIZE_T n{};
    return address>=65536 && ReadProcessMemory(GetCurrentProcess(),
        reinterpret_cast<const void*>(address),&result,sizeof(T),&n) && n==sizeof(T);
}
struct Observer {
    DWORD previous{};
    ULONGLONG lastChange{};
    bool started=false;
    Scene classify(ULONGLONG now,DWORD clock,bool vehicle){
        if(!lastChange||previous!=clock){
            started=lastChange!=0;
            lastChange=now;
            previous=clock;
        }
        if(!started)return Scene::loading;
        if(now-lastChange>=3000)return Scene::paused;
        if(!vehicle)return Scene::foot;
        return Scene::vehicle;
    }
    Scene operator()(){
        const auto base=gameBase();
        if(!base)return Scene::playing;
        uintptr_t manager{},table{},vehicle{};
        DWORD clock{},wheel{};
        if(!sample(base+0xab5cdf8,manager)||!manager||
           !sample(manager,table)||table!=base+0x61da110||
           !sample(manager+0x964,wheel)||!wheel||wheel>256)
            return started?Scene::playing:Scene::loading;
        // Supported 1.0.2.1 timer accessor and its RIP-relative target.
        BYTE code[7]{};
        constexpr BYTE expected[]={0x8b,0x05,0x4a,0xc0,0x5c,0x0a,0xc3};
        if(!sample(base+0x5f2ef0,code)||memcmp(code,expected,sizeof code)||
           !sample(base+0x5f2ef0+6+0xa5cc04a,clock)||
           !sample(manager+0xf90,vehicle))
            return Scene::playing;
        return classify(GetTickCount64(),clock,vehicle!=0);
    }
};
struct View {
    Scene scene=Scene::playing;
    story::Info info{};
    travel::Trip trip{};
    unsigned stars{};
    leisure::Action action{};
    const leisure::Layout* layout{};
    leisure::Business business{};
    bool operator==(const View&) const=default;
};
View view(Scene scene,story::Info info,travel::Trip trip={},police::Status law={},leisure::Action action={},const leisure::Layout* layout=nullptr,uint32_t siteId=0){
    if(scene==Scene::loading)info={};
    if(scene==Scene::loading)trip={};
    if(scene==Scene::paused){info.mission=0;trip={nullptr,trip.area};}
    if(scene==Scene::paused||scene==Scene::loading)action={};
    // Activities can hold the same story runner as a mission. Give the
    // current activity priority over that runner's available map nodes.
    else if(action!=leisure::Action::none)info.mission=0;

    if(layout&&!((action==leisure::Action::range&&layout->flag==leisure::range)||
                 (action==leisure::Action::golf&&layout->flag==leisure::golf)||
                 (action==leisure::Action::race&&layout->flag==leisure::race)))layout=nullptr;
    if(scene==Scene::loading||scene==Scene::paused||!law.stars||law.stars>6)law={};
    // Preserve the original wanted-level-only presentation.
    return {scene,info,trip,law.stars,action,layout,action==leisure::Action::robbery?leisure::business(siteId):leisure::Business::store};
}
std::pair<string,string> builtin(View current){
    auto t=current.trip;
    string state=t.area?t.area->name:"";
    if(t.vehicle){
        string model=t.vehicle->title;
        // Omit only trailing four-digit model years.
        if(model.size()>7 && model.compare(model.size()-7,2," (")==0 &&
           model.back()==')' && model.find_first_not_of("0123456789",model.size()-5)==model.size()-1)
            model.resize(model.size()-7);
        state=state.empty()?model:model+" | "+state;
    }
    if(current.scene==Scene::foot&&!t.vehicle&&current.action==leisure::Action::none){
        state=state.empty()?"On Foot":"On Foot | "+state;
    }

    using leisure::Action;
    string details=description(current.scene);
    const char* locality=t.area&&t.area->locality?t.area->locality:"Leonida";
    if(current.scene==Scene::foot)details=string("Exploring ")+locality;
    if(current.scene==Scene::vehicle)details=string("Cruising through ")+locality;
    if(current.action==Action::robbery){
        details=leisure::robberyName(current.business);
        state=t.area?t.area->name:"";
        if(current.info.together&&current.info.lead!=story::Lead::unknown){
            if(!state.empty())state+=" | ";
            state+=current.info.lead==story::Lead::jason?"With Lucia":"With Jason";
        }
    }
    else if(current.action==Action::range){
        details=string("Shooting Range | ")+(current.layout?current.layout->label:"Target Practice");
        state=current.layout?current.layout->place:(t.area?locality:"");
    }else if(current.action==Action::golf){
        details=leisure::name(current.action);
        if(current.layout)state=current.layout->place;
    }else if(current.action==Action::race){
        details=current.layout?current.layout->label:"Racing";
        if(details=="Racing"||details=="Street Race")details="Competing in a Street Race";
    }
    else if(current.info.mission){
        auto id=current.info.mission;
        details="Story Mission";
        if(id>=2&&size_t(id-2)<std::size(story::entries)){
            const auto& entry=story::entries[id-2];
            if(entry.chapter)details="Chapter "+std::to_string(entry.chapter)+" | "+
                (*entry.name?entry.name:"Story Mission");
        }
    }
    else if(current.action!=Action::none)details=leisure::name(current.action);
    else if(current.scene==Scene::vehicle){
        if(current.info.together&&current.info.lead!=story::Lead::unknown)
            details=current.info.lead==story::Lead::jason?"Cruising with Lucia":"Cruising with Jason";
        else if(t.vehicle&&t.vehicle->kind==travel::Kind::air)details=string("Aviation | Flying over ")+locality;
        else if(t.vehicle&&t.vehicle->kind==travel::Kind::boat)details="Boating | Cruising the Coast";
    }
    if(current.info.together&&current.info.lead!=story::Lead::unknown){
        const char* partner=current.info.lead==story::Lead::jason?"Lucia":"Jason";
        if(!current.stars&&!current.info.mission&&current.action==Action::none&&current.scene==Scene::foot)details=string("Exploring with ")+partner;
    }
    if(current.stars){
        if(current.action==Action::none&&!current.info.mission){
            details="Police Pursuit";
            if(current.info.together&&current.info.lead!=story::Lead::unknown)
                details+=current.info.lead==story::Lead::jason?" with Lucia":" with Jason";
        }
        details+=" "+police::stars(current.stars);
    }
    // Do not repeat a city in both rows. Aircraft always keep the model
    // and pilot together when the destination is already in the flight line.
    if(details.starts_with("Aviation | ")||
       (t.area&&details.ends_with(string(" ")+t.area->name)&&state.ends_with(string(" | ")+t.area->name))){
        const auto split=state.find(" | ");
        if(split!=string::npos)state.resize(split);
    }
    // Keep the active character first whenever identification is available.
    if(current.info.lead!=story::Lead::unknown&&current.scene!=Scene::loading){
        const char* player=current.info.lead==story::Lead::jason?"Jason":"Lucia";
        state=state.empty()?string(player):string(player)+" | "+state;
    }
    // Use UTF-8 middle dots on the second line only.
    size_t pos=0;
    while((pos=state.find(" | ",pos))!=string::npos){
        state.replace(pos,3," \xC2\xB7 ");
        pos+=4;
    }
    return {details,state};
}
#include "Cards.h"
}
#include "Panel.h"
namespace presence {
enum class Result { disconnected, rejected, closed };
template<class Running, class Status,class Source=Observer>
Result session(HANDLE h,long long start,Running running,Status status,Source source={}) {
    if(!running()) return Result::closed;
    if(!send(h,0,R"({"v":1,"client_id":")"+string(appId)+R"("})"))return Result::disconnected;
    bool announced=false,accepted=false;
    bool artwork=true;
    unsigned seq=0;
    View sent{},pending{};
    unsigned lastRevision=0;
    leisure::Tracker tracker;
    ULONGLONG nextSample=0,changed=0,lastSent=0;
    auto deadline=GetTickCount64()+15000;
    auto publish=[&]{
        lastRevision=cards::revision.load();sent=pending;lastSent=GetTickCount64();
        deadline=lastSent+15000;
        accepted=false;
        return send(h,1,activity(GetCurrentProcessId(),start,sent,artwork,++seq));
    };
    while(running()) {
        auto now=GetTickCount64();
        if(!accepted && now>=deadline)return Result::disconnected;
        if(now>=nextSample){
            // Capture short robbery stages more frequently; IPC rate stays unchanged.
            nextSample=now+250;
            auto base=gameBase();
            auto scene=source();
            auto info=story::read(base);
            const leisure::Layout* layout=nullptr;
            police::Status law{};
            leisure::Action action{};
            uint32_t siteId=0;
            if(scene!=Scene::loading&&scene!=Scene::paused&&info.lead!=story::Lead::unknown){
                story::Players player{base};
                auto me=story::ptr(base+0xab56e38);
                law=police::read(player,me);
                const auto site=police::site(player,me);
                siteId=site.id;
                const auto sample=leisure::inspect(base);
                const auto flags=sample.flags;
                layout=sample.layout;
                action=tracker.sample(flags,site,scene==Scene::vehicle);
            }else if(scene!=Scene::paused){tracker={};}
            auto s=view(scene,info,travel::read(base,scene==Scene::vehicle),law,action,layout,siteId);
            cards::setLive(s);
            // Repeated changes to the vehicle or wanted level must not keep
            // restarting the debounce timer for the same activity.
            if(s!=pending){
                if(cards::category(s)!=cards::category(pending)||s.info.mission!=pending.info.mission||pending==sent)changed=now;
                pending=s;
            }
            if(accepted&&now-lastSent>=5000&&((pending!=sent&&now-changed>=1500)||lastRevision!=cards::revision.load()))
                if(!publish())return Result::disconnected;
        }
        DWORD bytes{};
        if(!PeekNamedPipe(h,nullptr,0,nullptr,&bytes,nullptr))return Result::disconnected;
        if(bytes<sizeof(Header)){Sleep(150);continue;}
        Header hdr{};
        if(!readAll(h,&hdr,sizeof hdr)||hdr.len>1024*1024)return Result::disconnected;
        string payload(hdr.len,'\0');
        if(!readAll(h,payload.data(),hdr.len))return Result::disconnected;
        if(hdr.code==2)return Result::rejected;
        if(hdr.code==3){if(!send(h,4,payload))return Result::disconnected;continue;}
        if(hdr.code!=1)continue;
        JsonObject obj{nullptr};
        if(!JsonObject::TryParse(winrt::to_hstring(payload),obj))return Result::disconnected;
        auto field=[&](const wchar_t* name) {
            auto val=obj.GetNamedValue(name,nullptr);
            return val && val.ValueType()==JsonValueType::String ? val.GetString() : winrt::hstring{};
        };
        auto evt=field(L"evt");
        if(evt==L"ERROR"){
            if(!announced||!artwork)return Result::rejected;
            artwork=false;
            if(!publish())return Result::disconnected;
            continue;
        }
        if(evt==L"READY"&&!announced&&running()){
            if(!publish())return Result::disconnected;
            announced=true;
        }
        if(announced && field(L"nonce")==winrt::to_hstring("gtavi-"+std::to_string(seq)) && field(L"cmd")==L"SET_ACTIVITY"){
            accepted=true;status(artwork);
        }
    }
    if(announced)send(h,1,R"({"cmd":"SET_ACTIVITY","args":{"pid":)"+std::to_string(GetCurrentProcessId())+R"(,"activity":null},"nonce":"gtavi-stop"})");
    return Result::closed;
}
#ifndef PRESENCE_TEST
DWORD WINAPI run(void* module) noexcept {
    try {
        HMODULE pinned{};
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
            reinterpret_cast<LPCWSTR>(module),&pinned)) return 1;
        report("Waiting for the supported GTA VI game module.");
        while(!inGame())Sleep(500);
        winrt::init_apartment();
        cards::load();
        if(auto thread=CreateThread(nullptr,0,panel::run,pinned,0,nullptr))CloseHandle(thread);
        // A slow network must never delay Discord.
        if(cards::snapshot().updatesOn)updates::start(pinned);
        auto start=std::time(nullptr);cards::sessionStart=start;
        while(inGame()){
            bool found=false;
            for(int i=0;i<10&&inGame();++i){
                auto name=LR"(\\.\pipe\discord-ipc-)"+std::to_wstring(i);
                HANDLE raw=CreateFileW(name.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,
                    OPEN_EXISTING,SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION,nullptr);
                if(raw==INVALID_HANDLE_VALUE)continue;
                Handle pipe(raw);found=true;
                report("Contacting Discord desktop.");
                auto result=session(raw,start,inGame,[&](bool art){cards::connected=true;report(art?
                    "Activity accepted by Discord (dynamic, artwork requested).":"Activity accepted by Discord (text fallback).");});
                cards::connected=false;
                if(result==Result::closed)break;
                if(result==Result::rejected)report("Discord rejected the activity.");
                else report("Disconnected. Retrying.");
                break;
            }
            if(!found)report("Waiting for Discord desktop.");
            for(int i=0;i<10&&inGame();++i)Sleep(500);
        }
        winrt::uninit_apartment();
    }catch(...){return 1;}
    return 0;
}
#endif
}
#ifndef PRESENCE_TEST
BOOL WINAPI DllMain(HINSTANCE dll,DWORD reason,void*) {
    if(reason==DLL_PROCESS_ATTACH) {
        // No IPC or waits under the loader lock. Lifetime follows the game process.
        HANDLE thread=CreateThread(nullptr,0,presence::run,dll,0,nullptr);
        if(thread)CloseHandle(thread);
    }
    return TRUE;
}
#endif




