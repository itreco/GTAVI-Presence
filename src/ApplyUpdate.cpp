#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include "UpdateCommon.h"
#include <shellapi.h>
#pragma comment(lib,"shell32.lib")

namespace updates {
inline Bytes signatureOf(const std::wstring& value){
    require(value.size()==128);
    auto digit=[](wchar_t c)->unsigned{
        if(c>=L'0'&&c<=L'9')return c-L'0';
        require(c>=L'a'&&c<=L'f');return c-L'a'+10;
    };
    Bytes result;
    for(size_t i=0;i<value.size();i+=2)result.push_back(BYTE(16*digit(value[i])+digit(value[i+1])));
    return result;
}
int apply(){
    int count{};
    std::unique_ptr<wchar_t*,decltype(&LocalFree)> args(CommandLineToArgvW(GetCommandLineW(),&count),LocalFree);
    require(args&&count==4);
    auto argv=args.get();
    const DWORD pid=std::stoul(argv[1]);
    auto signature=signatureOf(argv[3]);
    auto self=location(nullptr);
    require(self.filename()==helper);
    auto dir=self.parent_path();
    auto installed=dir/target, pending=dir/staged, previous=dir/backup;
    Handle game(OpenProcess(SYNCHRONIZE,FALSE,pid));
    require(bool(game));
    status(L"Signed update ready. Waiting for the game to close.");
    require(WaitForSingleObject(game.get(),INFINITE)==WAIT_OBJECT_0);
    if(fs::exists(dir/disabled)){status(L"Update cancelled by opt-out.");return 0;}
    // Recheck the pending file and the original after the wait. A manual
    // replacement or a modified download cancels the update.
    ReadFileLock old(installed,FILE_SHARE_READ|FILE_SHARE_DELETE);
    ReadFileLock next(pending,FILE_SHARE_READ|FILE_SHARE_DELETE);
    require(hex(digest(old.data))==argv[2]&&verified(next.data,signature));
    require(version(installed)==current&&version(pending)>current);
    if(fs::exists(previous)){
        ReadFileLock prior(previous,FILE_SHARE_READ|FILE_SHARE_DELETE);
        require(version(previous)<current || prior.data==old.data);
    }
    // Prepare a recoverable backup before the same-volume replacement.
    auto temp=dir/L"GTAVIPresence.asi.bak.new";
    writeNew(temp,old.data);
    constexpr DWORD flags=MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH;
    if(!MoveFileExW(temp.c_str(),previous.c_str(),flags)){
        DeleteFileW(temp.c_str());require(false);
    }
    // Rename the verified file by handle so a later path swap cannot substitute
    // a different binary after verification. The target must be closed first.
    Handle source(CreateFileW(pending.c_str(),GENERIC_READ|DELETE,FILE_SHARE_READ,
        nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
    BY_HANDLE_FILE_INFORMATION a{},b{};
    require(GetFileInformationByHandle(next.handle.get(),&a)&&GetFileInformationByHandle(source.get(),&b)&&
        a.dwVolumeSerialNumber==b.dwVolumeSerialNumber&&a.nFileIndexHigh==b.nFileIndexHigh&&
        a.nFileIndexLow==b.nFileIndexLow&&b.nNumberOfLinks==1);
    auto bytes=DWORD(installed.native().size()*sizeof(wchar_t));
    Bytes buffer(sizeof(FILE_RENAME_INFO)+bytes);
    auto rename=reinterpret_cast<FILE_RENAME_INFO*>(buffer.data());
    rename->ReplaceIfExists=TRUE;
    rename->FileNameLength=bytes;
    memcpy(rename->FileName,installed.c_str(),bytes);
    old.handle.reset();
    require(SetFileInformationByHandle(source.get(),FileRenameInfo,rename,DWORD(buffer.size()))!=0);
    status(L"Update installed. Previous version saved as GTAVIPresence.asi.bak.");
    return 0;
}
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
    try{return updates::apply();}
    catch(...){updates::status(L"Update cancelled. Original plugin retained.");return 1;}
}

