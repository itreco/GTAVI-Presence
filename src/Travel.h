#pragma once
#include "Story.h"
namespace travel {
using namespace story;
enum class Kind { car, bike, air, boat };
struct Model {uint64_t key;const char* title;Kind kind;};
constexpr Model models[]={
#include "Vehicles.inc"
};
struct Area {const char* name;bool broad;const char* locality=nullptr;};
constexpr Area areas[]={
#include "Areas.inc"
};
struct Point {short x,y;uint8_t area;};
constexpr Point points[]={
#include "Points.inc"
};
enum class Seat {unknown,driver,passenger};
struct Trip {
    const Model* vehicle{};
    const Area* area{};
    Seat seat=Seat::unknown;
    bool operator==(const Trip&)const=default;
};
inline const Model* lookup(uint64_t key){
    auto it=std::lower_bound(std::begin(models),std::end(models),key,
        [](const Model& m,uint64_t k){return m.key<k;});
    return it!=std::end(models)&&it->key==key?it:nullptr;
}
// Estimate a district from its closest mapped places. A county is a lower
// priority fallback. Publish no district for remote or invalid positions.
inline const Area* district(PackedPosition pos){
    float x=pos.x+32.f*pos.cellX,y=pos.y+32.f*pos.cellY;
    if(!std::isfinite(x)||!std::isfinite(y)||(!x&&!y))return nullptr;
    float nearest=550*550,countyLimit=1100*1100;
    const Area* county=nullptr;
    int best=-1;
    for(auto p:points){
        float dx=x-p.x,dy=y-p.y,d=dx*dx+dy*dy;
        if(areas[p.area].broad){
            if(d<countyLimit){countyLimit=d;county=&areas[p.area];}
        }else if(d<550*550){
            if(d<nearest){best=p.area;nearest=d;}
        }
    }
    if(best<0)return county;
    // Keep the closest credible neighbourhood. Avoid a dense downtown
    // cluster outweighing sparse markers in the district next door.
    return &areas[best];
}
inline const Model* modelOf(Addr b,Addr car){
    Addr archetype=ptr(car+0x20);
    if(!archetype)return nullptr;
    auto index=field<uint32_t>(archetype+0x5c,0x3fffff)&0x3fffff;
    auto flags=ptr(b+0x76d5cc0),slots=ptr(b+0x76d5c98);
    auto stride=word(b+0x76d5ca0);
    if(index==0x3fffff||!flags||!slots||stride<8||stride>4096||
       !(field<BYTE>(flags+index/8)&(1u<<(index%8))))return nullptr;
    auto record=ptr(slots+Addr(index)*stride);
    return record?lookup(ptr(record+0x60)):nullptr;
}
// Vehicle occupants are generation-checked ped pool handles. Seat zero
// in the physical array corresponds to the game's driver seat (-1).
inline Seat seatOf(Players players,Addr car,Addr me){
    auto id=word(car+0x9c);
    auto desc=players.base+0xabbf3b0+((id>>17)&31)*0x238;
    auto width=word(desc+0x14);
    auto column=field<BYTE>(desc+0x77,255);
    auto slots=ptr(desc+0x20),banks=ptr(desc+0x30);
    if(!slots||!banks||width>4096||column==255||column>=width)return Seat::unknown;
    auto idx=field<uint16_t>(slots+2ull*((id&0x1ffff)*width+column),0xffff);
    auto data=ptr(banks+16*column),stride=ptr(banks+16*column+8);
    if(idx==0xffff||!data||stride<0xc4||stride>0x100000)return Seat::unknown;
    auto seats=data+idx*stride+0x84;
    auto pool=ptr(players.base+0xabb6918);
    for(unsigned i=0;i<16;++i){
        auto key=field<uint32_t>(seats+i*4,0x1ffff);
        if(players.poolEntry(pool,key,true)==me)return i?Seat::passenger:Seat::driver;
    }
    return Seat::unknown;
}
inline Trip read(Addr base,bool inVehicle){
    if(!supported(base))return {};
    auto me=ptr(base+0xab56e38);
    if(!me)return {};
    Trip trip;
    PackedPosition pos{};
    if(copy(me+0x70,&pos,sizeof pos))trip.area=district(pos);
    if(inVehicle){
        Players p{base};
        auto car=p.car(me);
        if(!car)car=ptr(ptr(base+0xab5cdf8)+0xf90);
        if(car){
            trip.vehicle=modelOf(base,car);
            if(trip.vehicle)trip.seat=seatOf(p,car,me);
        }
    }
    return ptr(base+0xab56e38)==me?trip:Trip{};
}
inline std::string ride(Trip t){
    if(!t.vehicle)return {};
    const auto& m=*t.vehicle;
    const char* verb=m.kind==Kind::bike?"On ":"In ";
    if(t.seat==Seat::passenger)verb=m.kind==Kind::bike?"Riding on ":"Riding in ";
    else if(t.seat==Seat::driver){
        verb=m.kind==Kind::bike?"Riding ":m.kind==Kind::air?"Flying ":m.kind==Kind::boat?"Piloting ":"Driving ";
    }
    auto article=std::strchr("AEIOU",m.title[0])?"an ":"a ";
    return std::string(verb)+article+m.title;
}
}
