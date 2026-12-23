#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <initializer_list>
#include <string>
#include <string_view>

// Read-only local game data for Xbox 1.0.2.1.
namespace story {
using Cell = uint64_t;
struct Entry { uint32_t node; const char* name; bool requireScript=false; unsigned chapter=0; };
inline constexpr Entry entries[] = {
#include "Stories.inc"
};
enum class Lead : uint8_t { unknown, jason, lucia };
constexpr uint32_t jason=0x072b3ff4, lucia=0xd058819f;
constexpr Lead identify(uint32_t key){
    return key==jason ? Lead::jason : key==lucia ? Lead::lucia : Lead::unknown;
}
struct Info {
    uint16_t mission=0; // 0 free roam, 1 uncertain title, 2+ table index
    Lead lead=Lead::unknown;
    bool together=false;
    bool operator==(const Info&) const = default;
};
static_assert(sizeof(Info)==4);
inline std::string state(Info info,const std::string& stars={}){
    if(info.lead==Lead::unknown)return {};
    bool male=info.lead==Lead::jason;
    std::string line=male?"Playing as Jason":"Playing as Lucia";
    if(!stars.empty())line+=" "+stars;
    if(info.together)line+=male?"  |  With Lucia":"  |  With Jason";
    return line;
}
inline std::string title(Info info,const char* fallback){
    if(!info.mission)return fallback;
    if(info.mission<2||info.mission>=2+std::size(entries))return "Playing a Story Mission";
    return std::string("Mission: ")+entries[info.mission-2].name;
}
struct Flow {BOOL running,ticking,busy;int count;};
inline uint16_t selectMission(Flow flow,const uint32_t* nodes,int count){
    // Active nodes can also represent missions the player hasn't started.
    if(flow.busy||flow.ticking||!flow.running||!nodes||count<=0||count!=flow.count)return 0;
    uint16_t pick=0;
    for(int n=0;n<count;++n){
        for(uint16_t i=0;i<std::size(entries);++i){
            if(nodes[n]!=entries[i].node)continue;
            if(!*entries[i].name || entries[i].requireScript)return 1;
            if(pick && std::string_view(entries[pick-2].name)!=entries[i].name)return 1;
            pick=uint16_t(i+2);
            break;
        }
    }
    return pick;
}
struct Ref {
    Cell a{},b{};
    explicit operator bool() const {return a||b;}
    bool operator==(const Ref&) const =default;
};
struct Position {float x,y,z,pad;};
inline bool accompanying(bool sameVehicle,bool sameGroup,bool activePartner,float metersSquared){
    return sameVehicle || ((sameGroup||activePartner) && metersSquared>=0 && metersSquared<=35*35);
}

}
#include "GameData.h"
