// GTAVI Presence - game-scoped Discord IPC client for VODKA
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winrt/Windows.Data.Json.h>
#include <string>
#include <algorithm>
#include <ctime>
#include <cstdio>
#include <memory>
#include "Story.h"
#include "Travel.h"
#pragma comment(lib,"windowsapp.lib")

namespace presence {
using namespace winrt::Windows::Data::Json;
using std::string;

constexpr wchar_t image[] = L"larp-image-b99f876b74d4a77f.dll"; // GTA VI 1.0.2.1
struct Close { void operator()(HANDLE h) const {CloseHandle(h);} };
using Handle = std::unique_ptr<void,Close>;
bool inGame() {return GetModuleHandleW(image)!=nullptr;}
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
enum class Scene { loading, paused, foot, vehicle, radio, spotify, playing };
constexpr auto logo="https://www.rockstargames.com/VI/_next/static/media/logo_vi.13u0vs8.9roug.png";
const char* description(Scene s) {
    switch(s){
        case Scene::loading:return "Loading into Leonida";
        case Scene::paused:return "Taking a break";
        case Scene::foot:return "Exploring Leonida on foot";
        case Scene::vehicle:return "In a vehicle";
        case Scene::radio:return "Tuned in to the radio";
        case Scene::spotify:return "Listening to Spotify in the car";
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
    Scene classify(ULONGLONG now,DWORD clock,bool vehicle,bool radio,DWORD station){
        if(!lastChange||previous!=clock){
            started=lastChange!=0;
            lastChange=now;
            previous=clock;
        }
        if(!started)return Scene::loading;
        if(now-lastChange>=3000)return Scene::paused;
        if(!vehicle)return Scene::foot;
        if(!radio)return Scene::vehicle;
        return station==0xf60cf1ea ? Scene::spotify : Scene::radio;
    }
    Scene operator()(){
        const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(image));
        if(!base)return Scene::playing;
        uintptr_t manager{},table{},vehicle{},current{},asset{};
        DWORD clock{},station{},wheel{};
        BYTE on{};
        if(!sample(base+0xab5cdf8,manager)||!manager||
           !sample(manager,table)||table!=base+0x61da110||
           !sample(manager+0x964,wheel)||!wheel||wheel>256)
            return started?Scene::playing:Scene::loading;
        // Supported 1.0.2.1 timer accessor and its RIP-relative target.
        BYTE code[7]{};
        constexpr BYTE expected[]={0x8b,0x05,0x4a,0xc0,0x5c,0x0a,0xc3};
        if(!sample(base+0x5f2ef0,code)||memcmp(code,expected,sizeof code)||
           !sample(base+0x5f2ef0+6+0xa5cc04a,clock)||
           !sample(manager+0xf90,vehicle)||!sample(manager+0x1000,on))
            return Scene::playing;
        if(vehicle && on==1 && sample(manager+0xf60,current) && current &&
           sample(current+0x360,asset) && asset)sample(asset+8,station);
        return classify(GetTickCount64(),clock,vehicle!=0,on==1&&current!=0,station);
    }
};
struct View {
    Scene scene=Scene::playing;
    story::Info info{};
    travel::Trip trip{};
    bool operator==(const View&) const=default;
};
View view(Scene scene,story::Info info,travel::Trip trip={}){
    if(scene==Scene::loading)info={};
    if(scene==Scene::loading||scene==Scene::paused)trip={};
    if(scene==Scene::paused)info.mission=0;
    else if(info.mission&&scene!=Scene::spotify&&scene!=Scene::radio)scene=Scene::playing;
    return {scene,info,trip};
}
string activity(DWORD pid,long long start,View current,bool artwork=true,unsigned seq=0) {
    string extra=artwork ? string(R"(,"assets":{"large_image":")")+logo+
        R"(","large_text":"Grand Theft Auto VI"})" : "";
    auto state=story::state(current.info);
    auto details=story::title(current.info,description(current.scene));
    auto append=[](string& line,const string& label){
        if(label.empty())return;
        if(!line.empty())line+=" | ";
        line+=label;
    };
    auto t=current.trip;
    if(current.info.mission){
        if(t.vehicle)append(state,t.vehicle->title);
        if(t.area)append(state,t.area->name);
    }else if(t.vehicle){
        details=travel::ride(t);
        if(t.area)append(details,t.area->name);
    }else if(t.area){
        if(current.scene==Scene::foot)details=string("On foot in ")+t.area->name;
        else append(details,t.area->name);
    }
    if(current.info.mission||t.vehicle){
        if(current.scene==Scene::spotify)append(state,"Spotify");
        else if(current.scene==Scene::radio)append(state,"Radio");
    }
    if(!state.empty())extra+=",\"state\":\""+state+"\"";
    return R"({"cmd":"SET_ACTIVITY","args":{"pid":)"+std::to_string(pid)
        +R"(,"activity":{"type":0,"name":"Grand Theft Auto VI","details":")"
        +details+"\""+extra+R"(,"timestamps":{"start":)"
        +std::to_string(start)+R"(}}},"nonce":"gtavi-)"+std::to_string(seq)+R"("})";
}
enum class Result { disconnected, rejected, closed };
template<class Running, class Status,class Source=Observer>
Result session(HANDLE h,long long start,Running running,Status status,Source source={}) {
    if(!running()) return Result::closed;
    if(!send(h,0,R"({"v":1,"client_id":")"+string(appId)+R"("})"))return Result::disconnected;
    bool announced=false,accepted=false;
    bool artwork=true;
    unsigned seq=0;
    View sent{},pending{};
    ULONGLONG nextSample=0,changed=0,lastSent=0;
    auto deadline=GetTickCount64()+15000;
    auto publish=[&]{
        sent=pending;lastSent=GetTickCount64();
        deadline=lastSent+15000;
        accepted=false;
        return send(h,1,activity(GetCurrentProcessId(),start,sent,artwork,++seq));
    };
    while(running()) {
        auto now=GetTickCount64();
        if(!accepted && now>=deadline)return Result::disconnected;
        if(now>=nextSample){
            nextSample=now+750;
            auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(image));
            auto scene=source();
            auto s=view(scene,story::read(base),travel::read(base,
                scene==Scene::vehicle||scene==Scene::radio||scene==Scene::spotify));
            if(s!=pending){pending=s;changed=now;}
            if(accepted&&pending!=sent&&now-changed>=1500&&now-lastSent>=5000)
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
        auto start=std::time(nullptr);
        winrt::init_apartment();
        while(inGame()){
            bool found=false;
            for(int i=0;i<10&&inGame();++i){
                auto name=LR"(\\.\pipe\discord-ipc-)"+std::to_wstring(i);
                HANDLE raw=CreateFileW(name.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,
                    OPEN_EXISTING,SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION,nullptr);
                if(raw==INVALID_HANDLE_VALUE)continue;
                Handle pipe(raw);found=true;
                report("Contacting Discord desktop.");
                auto result=session(raw,start,inGame,[&](bool art){report(art?
                    "Activity accepted by Discord (dynamic, artwork requested).":"Activity accepted by Discord (text fallback).");});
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


