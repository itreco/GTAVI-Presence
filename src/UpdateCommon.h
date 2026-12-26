#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <filesystem>
#include <vector>
#include <array>
#include <memory>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <cstdio>
#include "ReleaseKey.h"
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"version.lib")
namespace updates {
namespace fs=std::filesystem;
using Bytes=std::vector<unsigned char>;
using Hash=std::array<unsigned char,32>;
using Version=std::array<unsigned,3>;
constexpr Version current{2,5,0};
constexpr DWORD limit=8*1024*1024;
constexpr wchar_t target[]=L"GTAVIPresence.asi";
constexpr wchar_t disabled[]=L"GTAVIPresence.no-update";
constexpr wchar_t staged[]=L"GTAVIPresence.asi.pending";
constexpr wchar_t helper[]=L"GTAVIPresence-Apply-2.5.exe";
constexpr wchar_t backup[]=L"GTAVIPresence.asi.bak";
struct Closer { void operator()(HANDLE h)const{if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);} };
using Handle=std::unique_ptr<void,Closer>;
inline void require(bool ok){if(!ok)throw std::runtime_error("Update unavailable");}
inline fs::path location(HMODULE m){
    wchar_t path[32768];
    DWORD n=GetModuleFileNameW(m,path,32768);
    require(n&&n<32768);
    return path;
}
inline Hash digest(const Bytes& b){
    Hash out{};
    BCRYPT_ALG_HANDLE alg{};
    require(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0);
    auto result=BCryptHash(alg,nullptr,0,const_cast<PUCHAR>(b.data()),DWORD(b.size()),out.data(),32);
    BCryptCloseAlgorithmProvider(alg,0);
    require(result==0);
    return out;
}
template<class T> inline std::wstring hex(const T& b){
    std::wstring result;
    for(auto c:b){
        constexpr wchar_t digits[]=L"0123456789abcdef";
        result+=digits[c>>4];result+=digits[c&15];
    }
    return result;
}
inline bool verified(const Bytes& file,const Bytes& signature){
    if(signature.size()!=64||file.empty()||file.size()>limit)return false;
    auto hash=digest(file);
    static_assert(sizeof(releasePoint)==64);
    struct {BCRYPT_ECCKEY_BLOB header; BYTE xy[64];} pub{{BCRYPT_ECDSA_PUBLIC_P256_MAGIC,32},{}};
    memcpy(pub.xy,releasePoint,64);
    BCRYPT_ALG_HANDLE alg{};
    BCRYPT_KEY_HANDLE key{};
    require(BCryptOpenAlgorithmProvider(&alg,BCRYPT_ECDSA_P256_ALGORITHM,nullptr,0)==0);
    bool ok=BCryptImportKeyPair(alg,nullptr,BCRYPT_ECCPUBLIC_BLOB,&key,
        reinterpret_cast<PUCHAR>(&pub),sizeof(pub),0)==0 &&
        BCryptVerifySignature(key,nullptr,hash.data(),32,const_cast<PUCHAR>(signature.data()),64,0)==0;
    if(key)BCryptDestroyKey(key);
    BCryptCloseAlgorithmProvider(alg,0);
    return ok;
}
inline Version version(const fs::path& p){
    DWORD unused{};
    DWORD n=GetFileVersionInfoSizeW(p.c_str(),&unused);
    require(n&&n<=limit);
    Bytes data(n);
    require(GetFileVersionInfoW(p.c_str(),0,n,data.data())!=0);
    VS_FIXEDFILEINFO* v{};UINT size{};
    require(VerQueryValueW(data.data(),L"\\",reinterpret_cast<void**>(&v),&size)&&
        size>=sizeof(*v)&&v->dwSignature==VS_FFI_SIGNATURE);
    return {HIWORD(v->dwFileVersionMS),LOWORD(v->dwFileVersionMS),HIWORD(v->dwFileVersionLS)};
}
struct ReadFileLock {
    Handle handle;
    Bytes data;
    explicit ReadFileLock(const fs::path& path,DWORD share=FILE_SHARE_READ):
        handle(CreateFileW(path.c_str(),GENERIC_READ,share,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr)){
        BY_HANDLE_FILE_INFORMATION info{};
        require(GetFileInformationByHandle(handle.get(),&info)&&!(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&
            !info.nFileSizeHigh&&info.nFileSizeLow&&info.nFileSizeLow<=limit);
        data.resize(info.nFileSizeLow);
        DWORD got{};
        require(ReadFile(handle.get(),data.data(),DWORD(data.size()),&got,nullptr)&&got==data.size());
    }
};
inline void writeNew(const fs::path& path,const Bytes& data){
    Handle f(CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
    require(f.get()!=INVALID_HANDLE_VALUE);
    DWORD n{};
    if(!WriteFile(f.get(),data.data(),DWORD(data.size()),&n,nullptr)||n!=data.size()||!FlushFileBuffers(f.get())){
        f.reset();DeleteFileW(path.c_str());require(false);
    }
}
inline void status(const wchar_t* text) noexcept{
    OutputDebugStringW(text);
    wchar_t folder[32768];
    DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",folder,32768);
    if(!n||n>=32768)return;
    try{
        auto dir=fs::path(folder)/L"GTAVIPresence";
        CreateDirectoryW(dir.c_str(),nullptr);
        auto path=dir/L"update.log";
        Handle log(CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,OPEN_ALWAYS,FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
        BY_HANDLE_FILE_INFORMATION info{};
        if(!GetFileInformationByHandle(log.get(),&info)||info.nNumberOfLinks!=1||(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))return;
        SYSTEMTIME time{};GetLocalTime(&time);
        char line[300]{};
        int len=sprintf_s(line,"%04d-%02d-%02d %02d:%02d:%02d  %ls\r\n",time.wYear,time.wMonth,time.wDay,time.wHour,time.wMinute,time.wSecond,text);
        DWORD written{};
        if(len>0&&WriteFile(log.get(),line,DWORD(len),&written,nullptr))SetEndOfFile(log.get());
    }catch(...){}
}
}
