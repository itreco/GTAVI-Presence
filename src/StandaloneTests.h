#pragma once
#include <cassert>
namespace fixture {
using namespace story;
template<class T> void put(Addr p,T value){std::memcpy(reinterpret_cast<void*>(p),&value,sizeof value);}
struct Block {
    void* p;
    explicit Block(size_t bytes):p(VirtualAlloc(nullptr,bytes,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)){assert(p);}
    ~Block(){VirtualFree(p,0,MEM_RELEASE);}
    Addr at(unsigned offset=0)const{return reinterpret_cast<Addr>(p)+offset;}
};
inline void test(){
    // A local synthetic 1.0.2.1 address space, never a live game process.
    Block image(0xb06d000),pool(0x20000),arena(0x10000),types(0x400000);
    auto b=image.at();
    assert(!supported(b));
    put<WORD>(b,IMAGE_DOS_SIGNATURE);put<DWORD>(b+0x3c,0x100);
    IMAGE_NT_HEADERS64 nt{};nt.Signature=IMAGE_NT_SIGNATURE;
    nt.FileHeader.TimeDateStamp=0x6af783d4;nt.OptionalHeader.SizeOfImage=0xb06d000;
    put(b+0x100,nt);put(b+0x5f2ef0,0xc04a058bu);
    assert(supported(b));
    auto x=pool.at(),me=x+0x2000,other=x+0x3000,manager=x+0x4000;
    put(b+0xab56e38,me);put(b+0xa94b7a8,manager);
    put(manager+0x138,lucia);put<BYTE>(manager+0x13c,1);
    put(b+0xa9ec8e8,x);put(x+0x20,1u);put(x+0x18,x+128);put(x+128,x+256);
    put(x+256,lucia);put(x+264,x+512);put(x+512+0x38,x+1024);put(x+1024+0x1b0,1u);
    auto p=x+0x1000;
    put(b+0xabb6918,p);put(p,me);put(p+8,0x1000u);put(p+0x28,p+128);
    auto slots=x+0x5000,banks=x+0x6000,c=x+0x7000;
    put(me+0x9c,0x60000u);put(other+0x9c,0x60001u);
    put(b+0xabbeecc,128u);put(b+0xabbeed8,slots);put(b+0xabbeee8,banks);
    put(banks+0x300,c);put<Addr>(banks+0x308,256);
    put(b+0xa9ec8f0,c+256);put(c+256,c+512);put(c+256+8,256u);
    put(c+256+0x28,c+800);put(c+512+0x50,c+1024);put(c+1024,jason);
    put(me+0x70,PackedPosition{15,2,3,1,1});
    put(other+0x70,PackedPosition{-15,2,3,2,1});
    Players players{b};
    assert(players.snapshot().lead==Lead::jason && players.snapshot().together);
    put(other+0x70,PackedPosition{-15,2,3,6,1});
    assert(!players.snapshot().together);
    put(banks+0x470,c+2048);put<Addr>(banks+0x478,0x1000);
    put<uint16_t>(slots+(128+0x47)*2,1);
    put(c+2048+0x10,32u);put(c+6144+0x10,32u);
    put(c+2048+0x898,x);put(c+6144+0x898,x);
    assert(players.snapshot().together);
    {
        auto car=x+0x18000,asset=car+0x200,models=car+0x400;
        put(c+2048+0x898,car);put(car+0x20,asset);
        put(asset+0x5c,3u);put(b+0x76d5cc0,models);put<BYTE>(models,8);
        put(b+0x76d5c98,models+64);put(b+0x76d5ca0,8u);
        put(models+64+24,models+128);put(models+128+0x60,0x370be17e0b6b7ed5ull);
        auto desc=b+0xabbf3b0+2*0x238;
        put(car+0x9c,0x40000u);put(desc+0x14,4u);put<BYTE>(desc+0x77,1);
        put(desc+0x20,car+0x800);put(desc+0x30,car+0x900);
        put(car+0x910,car+0x1000);put<Addr>(car+0x918,0x200);
        put(me+0x70,PackedPosition{-6,12,0,60,13});
        auto trip=travel::read(b,true);
        assert(trip.area&&std::string_view(trip.area->name)=="Ocean Beach");
        assert(travel::ride(trip)=="Driving a Sugoi");
        put(car+0x1084,1u);
        assert(travel::ride(travel::read(b,true))=="Riding in a Sugoi");
        put<BYTE>(models,0);assert(!travel::read(b,true).vehicle);
        assert(!travel::read(b,false).vehicle);
        put(c+2048+0x898,x);put(me+0x70,PackedPosition{15,2,3,1,1});
    }
    put(c+6144+0x898,Addr{});put<BYTE>(manager+0x13c,0);
    assert(!players.snapshot().together);
    put(banks+0x230,c+0x4000);put<Addr>(banks+0x238,128);
    put<uint16_t>(slots+(128+0x23)*2,1);
    put(c+0x4018,1u);put(c+0x4098,1u);put(b+0x99fcb78,c);
    put(other+0x70,PackedPosition{-15,2,3,2,1});
    assert(players.snapshot().together);
    put(c+1024,lucia);put(x+256,jason);
    assert(players.snapshot().lead==Lead::lucia && players.snapshot().together);
    auto root=arena.at(),table=types.at(),owner=x+0x14000;
    put(b+0xabce1e8,root);
    auto tag=[&](Addr obj,unsigned type,bool store=false){
        auto rec=table+0x88ull*type,prog=owner+(store?128:0);
        put(obj,rec|0xa500000000000000ull);put(rec+0x1c,type);
        put(rec+0x50,prog);put(prog+0x10,store?0x17ca1d94u:0x08d17348u);put(prog+0x30,table);
    };
    auto ctl=root+0x500,runner=root+0x600,ctx=root+0x700,dict=root+0x800,arr=root+0x900;
    tag(ctl,17881);tag(runner,15749);tag(ctx,19552);tag(root+0x100,3830);
    tag(root+0x200,3869,true);tag(root+0x300,14843);
    put(ctl+8,root+0x100);put(ctl+16,runner);put(ctl+32,root+0x200);
    put(runner+8,ctx);put(ctx+16,root+0x300);put(ctx+24,dict);
    put(dict,table);put(table+0x34,0x8000004au);put(dict+16,arr);
    put(dict+24,2u);put(arr+16,24u);put(arr+48,0x8584206eu);
    MissionReader reader;
    assert(title({reader.poll(b)},"")=="Mission: Gone Fishing");
    put(arr+72,0x286e9662u);assert(reader.poll(b)==1);
    put<int>(arr+64,-1);put(dict+36,1u);assert(reader.poll(b)>=2);
    put<BYTE>(runner+32,1);assert(!reader.poll(b));
    put<BYTE>(runner+32,0);put<BYTE>(ctl+56,1);assert(!reader.poll(b));
    put<BYTE>(ctl+56,0);put(dict+24,999999u);assert(!reader.poll(b));
    put(dict+24,2u);put(ctl+16,Addr{});assert(!reader.poll(b));
    puts("PASS: standalone player, ride, partner distance, group, story discovery, ambiguity, invalid data");
}
}
