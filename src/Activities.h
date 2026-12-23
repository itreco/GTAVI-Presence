#pragma once
namespace leisure {
enum class Action { none, robbery, race, golf, range, pool, gym };
inline const char* name(Action a){
    switch(a){
        case Action::robbery:return "Robbing a Store";
        case Action::race:return "Racing";
        case Action::golf:return "Mini Golf | Playing a Round";
        case Action::range:return "Shooting Range | Target Practice";
        case Action::pool:return "Bar | Playing Pool";
        case Action::gym:return "Gym | Working Out";
        default:return "";
    }
}
// Program identifiers from the local Kerosene scripts list. Route layouts
// and ambient spectators are not evidence of player participation.
enum Signal:unsigned {race=1,golf=2,range=4,pool=8,gym=16,rob=32,cashier=64,ambientGolf=128};
inline unsigned signal(uint32_t hash){
    switch(hash){
        case 0x3B87E6A5:return race;
        case 0x31E7EC5F:return golf;
        case 0xFF992F08:return range;
        case 0xDA956BAB:return pool;
        case 0x047430EA:return gym;
        case 0x315F9C5F:return rob;
        case 0x00434CC1:return cashier;
        case 0xEDB403DF:return ambientGolf; // log only
        default:return 0;
    }
}
struct Layout {uint32_t key;unsigned flag;const char *label,*place;};
inline constexpr Layout layouts[]={
#include "Layouts.inc"
};
struct Sample {
    unsigned flags{};
    const Layout* layout{};
    bool ambiguous{};
    void observe(uint32_t hash,const BYTE* data){
        unsigned flag=signal(hash);
        flags|=flag;
        if(!(flag&(race|range|golf)))return;
        for(unsigned i=0;i<0x88/sizeof(uint32_t);++i){
            uint32_t v{};
            std::memcpy(&v,data+4*i,4);
            if(v<65)continue;
            for(const auto& l:layouts)if(l.key==v&&l.flag==flag){
                if(layout&&layout!=&l)ambiguous=true;
                layout=&l;
            }
        }
    }
};
inline Sample inspect(story::Addr base){
    Sample result{};
    bool valid=story::MissionReader::liveScripts(base,[&](uint32_t hash,bool& matched,const auto& data){
        matched=signal(hash)!=0;
        if(matched)result.observe(hash,data);
        return true;
    });
    if(result.ambiguous)result.layout=nullptr;
    return valid?result:Sample{};
}
inline unsigned read(story::Addr base){return inspect(base).flags;}
struct Tracker {
    uint32_t site{};
    bool staged=false;
    Action sample(unsigned flags,police::Site local,bool vehicle){
        // Observed on both counter and display-case robberies. Ignore varying
        // site flags, but require common membership bits AND same-site stages.
        if(!local.id||local.id!=site||vehicle){site=local.id;staged=false;}
        if(local.id&&!vehicle){
            // Check progression for the same player and site. The low two
            // bits vary between visits (15/17, 1D/1F and 3C/3E).
            const bool member=(local.role&0x80004000u)==0x80004000u;
            const unsigned phase=local.role&0x3cu;
            if(member&&phase==0x14)staged=true;
            else if(member&&(phase==0x1c||phase==0x3c||phase==0x34)){
                // 34 appeared late in a reported robbery. Require prior staging.
                if(staged||(phase!=0x34&&(flags&rob)&&(flags&cashier))){
                    staged=true;
                    return Action::robbery;
                }
            }else staged=false;
        }
        if(vehicle)return (flags&race)?Action::race:Action::none;
        // Suppress ambiguous activities and anything that needs a vehicle.
        switch(flags&(golf|range|pool|gym)){
            case golf:return Action::golf;
            case range:return Action::range;
            case pool:return Action::pool;
            case gym:return Action::gym;
            default:return Action::none;
        }
    }
};
}
