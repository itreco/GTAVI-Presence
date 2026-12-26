#pragma once
#include <array>
#include <vector>
#include <algorithm>
#include <limits>

// Layout references: ragetools/vi-natives and ACDevkit/vicehook (src/flow.cpp,
// larp-support, MIT, copyright 2026 Ethan Aldrich, see VICEHOOK-LICENSE.txt).
// All reads target the current process. No game functions run on the IPC worker.
namespace story {
using Addr=uintptr_t;
inline bool copy(Addr p,void* dst,size_t size){
    SIZE_T got{};
    return p>=0x10000 && p<0x800000000000ull && size<0x800000000000ull-p &&
        ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(p),dst,size,&got) && got==size;
}
template<class T> T field(Addr p,T fallback={}){
    T v{};
    return copy(p,&v,sizeof v)?v:fallback;
}
inline Addr ptr(Addr p){return field<Addr>(p);}
inline uint32_t word(Addr p){return field<uint32_t>(p);}
inline bool supported(Addr base){
    if(!base||field<WORD>(base)!=IMAGE_DOS_SIGNATURE)return false;
    auto off=word(base+0x3c);
    if(!off||off>4096)return false;
    auto h=field<IMAGE_NT_HEADERS64>(base+off);
    // Launchers append sections. Check the actual 1.0.2.1 layout instead of
    // requiring the exact size of the VODKA wrapper.
    if(h.Signature!=IMAGE_NT_SIGNATURE || h.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
       h.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
       h.FileHeader.TimeDateStamp!=0x6af783d4 || h.OptionalHeader.SizeOfImage<0xabce1f0)return false;
    constexpr BYTE timer[]={0x8b,0x05,0x4a,0xc0,0x5c,0x0a,0xc3};
    BYTE code[sizeof timer]{};
    if(!copy(base+0x5f2ef0,code,sizeof code)||memcmp(code,timer,sizeof code))return false;
    // Both manager entries must resolve against the same image, including
    // offline inspection of an unrelocated image.
    auto origin=ptr(base+0x61da110)-0x2426610;
    return (origin==base || origin==h.OptionalHeader.ImageBase) &&
        ptr(base+0x61da120)==origin+0x807b80;
}
struct PackedPosition {float x,y,z;int16_t cellX,cellY;};
inline float separation(PackedPosition a,PackedPosition b){
    float x=(a.x-b.x)+32.f*(a.cellX-b.cellX);
    float y=(a.y-b.y)+32.f*(a.cellY-b.cellY);
    float z=a.z-b.z;
    return x*x+y*y+z*z;
}
struct Players {
    Addr base;
    // Resolve a component from the ped's entity index. Unallocated slots are 0xffff.
    Addr component(Addr actor,unsigned kind) const {
        if(!actor)return 0;
        auto id=word(actor+0x9c);
        if((id&0x3e0000)!=0x60000)return 0;
        auto width=word(base+0xabbeecc);
        auto slots=ptr(base+0xabbeed8),banks=ptr(base+0xabbeee8);
        if(!slots||!banks||width<=kind||width>4096)return 0;
        auto slot=field<uint16_t>(slots+2ull*((id&0x1ffff)*width+kind),0xffff);
        auto data=ptr(banks+kind*16),stride=ptr(banks+kind*16+8);
        if(slot==0xffff||!data||!stride||stride>0x100000)return 0;
        return data+slot*stride;
    }
    Addr poolEntry(Addr pool,uint32_t key,bool ped) const {
        auto index=key&0x1ffff;
        if(!pool||index==0x1ffff)return 0;
        auto tags=ptr(pool+0x28),data=ptr(pool);
        auto mask=word(pool+0x30),stride=word(pool+8);
        if(!tags||!data||!stride||stride>0x100000)return 0;
        uint32_t tag{};
        if(!copy(tags+index*4,&tag,4)||(tag&mask)!=mask)return 0;
        if(ped ? ((tag&0x7fe0000)!=(key&0xfffe0000)) : ((tag^key)>0x1ffff))return 0;
        return data+Addr(index)*stride;
    }
    Lead lead(Addr me) const {
        auto c=component(me,0x30);
        if(!c)return Lead::unknown;
        auto record=poolEntry(ptr(base+0xa9ec8f0),field<uint32_t>(c+0x48,0x1ffff),false);
        return record?identify(word(ptr(record+0x50))):Lead::unknown;
    }
    Addr actor(uint32_t name) const {
        auto registry=ptr(base+0xa9ec8e8);
        auto capacity=word(registry+0x20);
        if(!registry||!capacity||capacity>0x100000)return 0;
        auto item=ptr(ptr(registry+0x18)+8ull*(name%capacity));
        for(int i=0;item&&i<64;++i,item=ptr(item+16)){
            if(word(item)!=name)continue;
            auto handle=ptr(ptr(item+8)+0x38);
            if(!handle)return 0;
            return poolEntry(ptr(base+0xabb6918),field<uint32_t>(handle+0x1b0,0x1ffff),true);
        }
        return 0;
    }
    Addr car(Addr who) const {
        auto c=component(who,0x47);
        auto flags=word(c+0x10);
        return (flags&0x20)?ptr(c+0x898):(flags&0x800)?ptr(c+0x8e8):0;
    }
    Addr group(Addr who) const {
        auto c=component(who,0x23);
        auto count=word(c+0x18);
        if(!c||!count||count>4)return 0;
        auto index=field<BYTE>(c+0x14,255);
        return index==255?0:ptr(base+0x99fcb78+8ull*index);
    }
    Info snapshot() const {
        Info out{};
        auto me=ptr(base+0xab56e38);
        if(!me)return out;
        out.lead=lead(me);
        if(out.lead==Lead::unknown){
            if(actor(jason)==me)out.lead=Lead::jason;
            else if(actor(lucia)==me)out.lead=Lead::lucia;
            else return out;
        }
        uint32_t name=out.lead==Lead::jason?lucia:jason;
        auto other=actor(name);
        if(other&&other!=me){
            auto vehicle=car(me),team=group(me),manager=ptr(base+0xa94b7a8);
            bool paired=manager && field<BYTE>(manager+0x13c)==1 && word(manager+0x138)==name;
            PackedPosition a{},b{};
            float distance=copy(me+0x70,&a,sizeof a)&&copy(other+0x70,&b,sizeof b)?separation(a,b):-1.f;
            out.together=accompanying(vehicle&&vehicle==car(other),team&&team==group(other),paired,distance);
        }
        return ptr(base+0xab56e38)==me?out:Info{};
    }
};
}
#include "Mission.h"
