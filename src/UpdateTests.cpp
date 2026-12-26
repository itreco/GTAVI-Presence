#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include "Updater.h"
#include <cassert>
using namespace updates;
int wmain(int argc,wchar_t** argv){
    _set_error_mode(_OUT_TO_STDERR); winrt::init_apartment();
    assert(argc==3);
    auto dir=fs::absolute(argv[1]);
    auto mode=std::wstring(argv[2]);
    auto m=GetModuleHandleW(nullptr);
    auto file=ReadFileLock(dir.parent_path()/L"GTAVIPresence.asi").data;
    auto sig=ReadFileLock(dir.parent_path()/L"GTAVIPresence.asi.sig").data;
    assert(verified(file,sig));
    auto bad=sig;bad[0]^=1;assert(!verified(file,bad));
    for(auto tag:{L"v2.6",L"v2.6.0-beta",L"v2.6.0/..",L"v99999.0.0",L"v02.6.0"}){
        bool refused=false;
        try{parseTag(tag);}catch(...){refused=true;}assert(refused);
    }
    if(mode==L"cleanup"){
        cleanup(m,dir);
        assert(!fs::exists(dir/helper));
        return 0;
    }
    if(mode==L"disabled")writeNew(dir/disabled,{1});
    int calls=0;
    auto get=[&](std::wstring host,std::wstring path,DWORD cap)->Bytes{
        ++calls;
        if(mode==L"offline")throw std::runtime_error("offline");
        if(calls==1){
            assert(host==L"api.github.com");
            std::string tag=mode==L"older"?"v2.4.0":mode==L"same"?"v3.0.0":mode==L"wrong"?"v3.1.0":"v3.0.1";
            auto json="{\"draft\":false,\"prerelease\":false,\"tag_name\":\""+tag+"\"}";
            return Bytes(json.begin(),json.end());
        }
        assert(host==L"github.com");
        if(calls==2){assert(path.ends_with(L".asi.sig")&&cap==64);if(mode==L"missing")return {};return sig;}
        assert(calls==3&&path.ends_with(L".asi")&&cap==limit);
        if(mode==L"corrupt")file[16]^=1;
        return file;
    };
    bool failed=false;
    try{
        runCheck(m,dir,get);
        if(state==State::available){
            assert(calls==1&&!fs::exists(dir/helper)&&!fs::exists(dir/staged));
            if(mode==L"decline")return 0;
            state=State::downloading; // simulate a click on Download update
            download(m,dir,get);
        }
        assert(mode!=L"decline");
    }catch(...){failed=true;}
    if(mode==L"valid"||mode==L"tamper"||mode==L"cancel"){
        assert(!failed&&fs::exists(dir/helper)&&fs::exists(dir/staged));
        Sleep(1200);
        assert(version(dir/target)==current&&!fs::exists(dir/backup));
        if(mode==L"tamper"){DeleteFileW((dir/staged).c_str());file[100]^=1;writeNew(dir/staged,file);}
        if(mode==L"cancel")writeNew(dir/disabled,{1});
    }else{
        assert(!fs::exists(dir/helper)&&!fs::exists(dir/staged));
        if(mode==L"disabled")assert(!failed&&!calls);
        else if(mode==L"same"||mode==L"older")assert(!failed&&calls==1);
        else assert(failed);
    }
    return 0;
}

