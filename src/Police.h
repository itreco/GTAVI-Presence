#pragma once
namespace police {
using namespace story;
struct Status {
    unsigned stars{};
    bool pursuit{};
    // Unverified incident signals for local comparison with the player's HUD.
    bool incident{},active{},seen{};
    uint32_t evasion{};
    bool operator==(const Status&) const=default;
};

// Local player only, build 1.0.2.1. The two getters share the law component.
// Read their fields without calling the game on the Discord worker thread.
inline Status read(Players player,Addr me){
    auto law=player.component(me,0x4a);
    if(!law)return {};
    auto level=word(law+0x5f2c);
    if(level<1||level>6)return {};
    auto count=field<BYTE>(law+0x5dd9,255);
    Status result{level,count>0&&count!=255};
    auto key=field<uint32_t>(law+0x56f0,0x1ffff);
    auto pool=ptr(player.base+0xa02ceb8);
    auto incident=player.poolEntry(pool,key,false);
    if(incident&&word(pool+8)>0xb272&&word(incident+0x2b58)==1){
        BYTE active{},seen{};
        uint32_t evasion{};
        if(copy(incident+0xb272,&active,1)&&copy(incident+0xb26e,&seen,1)&&
           copy(incident+0xb22c,&evasion,sizeof evasion)&&
           field<uint32_t>(law+0x56f0,0x1ffff)==key&&player.poolEntry(pool,key,false)==incident){
            result.incident=true;
            result.active=(active&0x20)!=0;
            result.seen=(seen&4)!=0;
            result.evasion=evasion;
        }
    }
    if(player.component(me,0x4a)!=law||word(law+0x5f2c)!=level||
       ptr(player.base+0xab56e38)!=me)return {};
    return result;
}

inline std::string stars(unsigned n){
    std::string text;
    if(n<=6)for(unsigned i=0;i<n;++i)text+="\xE2\x98\x86";
    return text;
}

// Test only. A loaded robbery site could be a normal shop or an ambient event.
// Record the player's own membership, never infer a robbery from proximity.
struct Site {
    uint32_t id{},role{},flags{};
    bool operator==(const Site&) const=default;
};
inline Site site(Players player,Addr me){
    auto base=player.base;
    auto count=word(base+0xab76970);
    if(!me||!count||count>48)return {};
    auto pool=ptr(base+0xabb6918);
    if(!pool)return {};
    for(unsigned i=0;i<count;++i){
        auto slot=base+0xab767f0+8*i;
        auto location=ptr(slot);
        if(!location)continue;
        auto size=field<uint16_t>(location+0xf8);
        auto members=ptr(location+0xf0);
        if(!members||!size||size>128)continue;
        std::array<Addr,128> list{};
        if(!copy(members,list.data(),size*sizeof(Addr)))continue;
        for(auto entry:list){
            if(!entry)continue;
            auto key=field<uint32_t>(entry+0x10,0x1ffff);
            if((key&0x1ffff)!=(word(me+0x9c)&0x1ffff)||
               player.poolEntry(pool,key,true)!=me)continue;
            Site result{word(location+0x184),word(entry+0x18),word(entry+0x14)};
            if(ptr(slot)==location&&ptr(location+0xf0)==members&&
               word(entry+0x10)==key&&ptr(base+0xab56e38)==me)return result;
        }
    }
    return {};
}
}
