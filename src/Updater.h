#pragma once
#include "UpdateCommon.h"
#include <atomic>
#include <winhttp.h>
#include <winrt/Windows.Data.Json.h>
#pragma comment(lib,"winhttp.lib")

namespace updates {
struct NetClose {void operator()(HINTERNET h)const{WinHttpCloseHandle(h);}};
using Net=std::unique_ptr<void,NetClose>;
inline Bytes fetch(const wchar_t* host,const std::wstring& path,DWORD cap){
    Net session(WinHttpOpen(L"GTAVI-Presence/3.0.1",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0));
    require(session&&WinHttpSetTimeouts(session.get(),4000,4000,5000,8000));
    Net connection(WinHttpConnect(session.get(),host,INTERNET_DEFAULT_HTTPS_PORT,0));
    require(bool(connection));
    Net request(WinHttpOpenRequest(connection.get(),L"GET",path.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE));
    DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    DWORD disable=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
    require(request&&WinHttpSetOption(request.get(),WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof policy)
        &&WinHttpSetOption(request.get(),WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof disable));
    require(WinHttpSendRequest(request.get(),nullptr,0,nullptr,0,0,0)&&WinHttpReceiveResponse(request.get(),nullptr));
    DWORD code{},len=sizeof code;
    require(WinHttpQueryHeaders(request.get(),WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&len,nullptr)&&code==200);
    Bytes result;
    auto start=GetTickCount64();
    for(;;){
        BYTE block[16384];DWORD got{};
        require(GetTickCount64()-start<30000&&WinHttpReadData(request.get(),block,sizeof block,&got));
        if(!got)break;
        require(result.size()+got<=cap);
        result.insert(result.end(),block,block+got);
    }
    return result;
}
inline Version parseTag(const std::wstring& tag){
    Version v{};
    size_t pos=1;
    require(!tag.empty()&&tag[0]==L'v'&&tag.size()<=18);
    for(auto& part:v){
        if(&part!=&v[0])require(pos<tag.size()&&tag[pos++]==L'.');
        size_t begin=pos;
        while(pos<tag.size()&&tag[pos]>=L'0'&&tag[pos]<=L'9'){
            part=part*10+(tag[pos++]-L'0');require(part<=65535);
        }
        require(pos>begin&&(pos==begin+1||tag[begin]!=L'0'));
    }
    require(pos==tag.size());
    return v;
}
inline Bytes helperBytes(HMODULE module){
    auto r=FindResourceW(module,MAKEINTRESOURCEW(103),MAKEINTRESOURCEW(10));
    require(r!=nullptr);
    auto data=static_cast<const BYTE*>(LockResource(LoadResource(module,r)));
    auto size=SizeofResource(module,r);
    require(data&&size&&size<=limit);
    return Bytes(data,data+size);
}
inline void schedule(HMODULE module,const fs::path& dir,const Version& offered,const Bytes& file,const Bytes& sig){
    require(offered>current&&verified(file,sig));
    auto pending=dir/staged, exe=dir/helper;
    auto original=hex(digest(ReadFileLock(dir/target).data));
    auto program=helperBytes(module);
    writeNew(pending,file);
    bool created=false;
    try{
        ReadFileLock checkFile(pending,FILE_SHARE_READ|FILE_SHARE_DELETE);
        require(checkFile.data==file&&version(pending)==offered&&!fs::exists(dir/disabled));
        writeNew(exe,program);created=true;
        ReadFileLock executable(exe);
        require(executable.data==program);
        std::wstring command=L"\""+exe.wstring()+L"\" "+std::to_wstring(GetCurrentProcessId())+L" "+original+L" "+hex(sig);
        STARTUPINFOW si{};si.cb=sizeof si;
        PROCESS_INFORMATION info{};
        require(CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&si,&info)!=0);
        CloseHandle(info.hThread);CloseHandle(info.hProcess);
    }catch(...){
        if(created)DeleteFileW(exe.c_str());
        DeleteFileW(pending.c_str());throw;
    }
}
inline void cleanup(HMODULE module,const fs::path& dir){
    auto exe=dir/helper;
    if(!fs::exists(exe))return;
    // Only discard our own helper, never a user-supplied executable.
    auto bytes=ReadFileLock(exe).data;
    bool ours=bytes==helperBytes(module);
    if(!ours&&fs::exists(dir/backup)){
        // Read the previous version's resources without running its code.
        HMODULE old=LoadLibraryExW((dir/backup).c_str(),nullptr,LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE|LOAD_LIBRARY_AS_IMAGE_RESOURCE);
        if(old){
            try{ours=bytes==helperBytes(old);}catch(...){}
            FreeLibrary(old);
        }
    }
    if(ours&&DeleteFileW(exe.c_str()))DeleteFileW((dir/staged).c_str());
}

enum class State {idle,checking,currentBuild,available,downloading,ready,offline,failed,disabledByFile};
inline std::atomic<State> state{State::idle};
// Written only before publishing "available". Once offered, the tag stays
// immutable until the process exits, including across retries.
inline std::wstring offeredTag;
template<class Download>
void runCheck(HMODULE module,const fs::path& dir,Download get){
    cleanup(module,dir);
    if(fs::exists(dir/disabled)){state=State::disabledByFile;status(L"Update checks disabled.");return;}
    auto data=get(L"api.github.com",L"/repos/itreco/GTAVI-Presence/releases/latest",1024*1024);
    auto json=winrt::Windows::Data::Json::JsonObject::Parse(winrt::to_hstring(std::string(data.begin(),data.end())));
    require(!json.GetNamedBoolean(L"draft")&&!json.GetNamedBoolean(L"prerelease"));
    std::wstring tag(json.GetNamedString(L"tag_name"));
    if(parseTag(tag)<=current){state=State::currentBuild;status(L"No newer stable release available.");return;}
    offeredTag=tag;
    state=State::available;
    status(L"New version available. Waiting for menu approval.");
}
template<class Download>
void download(HMODULE module,const fs::path& dir,Download get){
    require(state.load()==State::downloading&&!fs::exists(dir/disabled));
    auto tag=offeredTag;
    auto offered=parseTag(tag);
    require(offered>current);
    auto base=L"/itreco/GTAVI-Presence/releases/download/"+tag+L"/GTAVIPresence.asi";
    auto sig=get(L"github.com",base+L".sig",64);
    require(sig.size()==64);
    auto file=get(L"github.com",base,limit);
    schedule(module,dir,offered,file,sig);
    state=State::ready;
}
inline DWORD WINAPI check(void* arg) noexcept{
    try{
        auto m=static_cast<HMODULE>(arg);
        auto path=location(m);
        require(!_wcsicmp(path.filename().c_str(),target));
        winrt::init_apartment();
        try{runCheck(m,path.parent_path(),fetch);}
        catch(...){state=State::offline;status(L"Update check unavailable.");}
        winrt::uninit_apartment();
    }catch(...){state=State::offline;}
    return 0;
}
inline DWORD WINAPI install(void* arg) noexcept{
    try{
        auto m=static_cast<HMODULE>(arg);
        download(m,location(m).parent_path(),fetch);
    }catch(...){state=State::failed;status(L"Download or verification failed. Current plugin unchanged.");}
    return 0;
}
inline void start(HMODULE m,bool approved=false){
    auto prior=state.load();
    if(approved?(prior!=State::available&&prior!=State::failed):
                (prior!=State::idle&&prior!=State::offline&&prior!=State::currentBuild))return;
    if(!state.compare_exchange_strong(prior,approved?State::downloading:State::checking))return;
    if(auto t=CreateThread(nullptr,0,approved?install:check,m,0,nullptr))CloseHandle(t);
    else state=prior;
}
}
