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
    nt.FileHeader.Machine=IMAGE_FILE_MACHINE_AMD64;
    nt.OptionalHeader.Magic=IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    put(b+0x100,nt);put<uint64_t>(b+0x5f2ef0,0xccc30a5cc04a058bull);
    put(b+0x61da110,b+0x2426610);
    assert(!supported(b));
    put(b+0x61da120,b+0x807b80);
    assert(supported(b));
    nt.OptionalHeader.SizeOfImage=0xb545000;
    put(b+0x100,nt);
    assert(supported(b));
    put<BYTE>(b+0x5f2ef6,0);
    assert(!supported(b));
    put<BYTE>(b+0x5f2ef6,0xc3);
    nt.OptionalHeader.SizeOfImage=0xb06d000;
    put(b+0x100,nt);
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
    {
        auto law=x+0xd000;
        put(banks+0x4a0,law);put<Addr>(banks+0x4a8,0x6800);
        assert(!police::read(players,me).stars);
        for(unsigned level=1;level<=6;++level){
            put(law+0x5f2c,level);
            auto s=police::read(players,me);
            assert(s.stars==level&&!s.pursuit);
        }
        put<BYTE>(law+0x5dd9,2);
        assert(police::read(players,me).pursuit);
        Block incidentData(0xc000);
        auto events=x+0x16000,record=incidentData.at();
        put(b+0xa02ceb8,events);put(events,record);put(events+8,0xc000u);
        put(events+0x28,events+128);put(record+0x2b58,1u);
        put<BYTE>(record+0xb272,32);put<BYTE>(record+0xb26e,4);put(record+0xb22c,2u);
        put<BYTE>(law+0x5dd9,0);put(law+0x5f2c,3u);
        auto signal=police::read(players,me);
        assert(signal.stars==3&&!signal.pursuit&&signal.incident&&signal.active&&signal.seen&&signal.evasion==2);
        put(events+128,0x20000u);assert(!police::read(players,me).incident);
        put(law+0x5f2c,7u);assert(!police::read(players,me).stars);
        put(law+0x5f2c,0u);assert(!police::read(players,me).pursuit);
        auto site=x+0x15000,people=site+0x300,member=people+0x100;
        put(b+0xab76970,1u);put(b+0xab767f0,site);put(site+0x184,123u);
        put(site+0xf0,people);put<uint16_t>(site+0xf8,1);put(people,member);
        put(member+0x10,1u);assert(!police::site(players,me).id);
        put(member+0x10,0u);put(member+0x18,8u);
        auto local=police::site(players,me);assert(local.id==123&&local.role==8);
        put<uint16_t>(site+0xf8,129);assert(!police::site(players,me).id);
        puts("PASS: wanted levels, pursuer count, invalid levels, local robbery site membership");
    }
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
    assert(reader.poll(b)==1); // marker without a live script
    put(arr+72,0x286e9662u);assert(reader.poll(b)==1);
    auto scripts=root+0x2000,first=root+0x3000,second=root+0x4000;
    put(b+0x9df7858,scripts);put<uint16_t>(b+0x9df7860,2);
    put(scripts,first);put(first+0x348,1u);put(first+0x2b8,0x5EC51E5Bu);
    assert(reader.poll(b)==1); // unrelated live script
    assert(!leisure::read(b));
    for(auto hash:{0x3B87E6A5u,0x31E7EC5Fu,0xFF992F08u,0xDA956BABu,0x047430EAu}){
        put(first+0x2b8,hash);
        assert(leisure::read(b)==leisure::signal(hash)&&leisure::signal(hash));
        put<BYTE>(first+0x344,4);
        assert(!leisure::read(b));
        put<BYTE>(first+0x344,0);
    }
    put(arr+48,0x1654C7A8u);put(arr+72,0xB2150F00u);
    for(auto hash:{0x5EC51E5Bu,0x7DDDED1Au,0x981EF5ACu,0x22B017C9u}){
        put(first+0x2b8,hash);
        assert(title({reader.poll(b)},"")=="Mission: Dubious Provenance");
    }
    put(scripts+8,second);put(second+0x348,2u);put(second+0x2b8,0x098C0329u);
    assert(reader.poll(b)==1);
    put<BYTE>(first+0x344,4);
    assert(title({reader.poll(b)},"")=="Mission: Dealer's Choice");
    put<uint16_t>(b+0x9df7860,2049);assert(reader.poll(b)==1);
    // Each story stage competes with a different title in the active list.
    // Verify both selection orders, including alternate nodes for one title.
    struct Mapping {uint32_t hash,node;};
    static constexpr Mapping mappings[]={
#include "MissionScripts.inc"
    };
    put<uint16_t>(b+0x9df7860,1);
    put<BYTE>(first+0x344,0);
    std::unordered_set<uint32_t> hashes;
    std::unordered_set<std::string_view> titles;
    size_t stages=0;
    for(auto m:mappings){
        assert(hashes.insert(m.hash).second);
        auto target=std::find_if(std::begin(entries),std::end(entries),
            [&](auto e){return e.node==m.node;});
        assert(target!=std::end(entries)&&*target->name);
        titles.insert(target->name);
        put(first+0x2b8,m.hash);
        for(auto e:entries){
            if(std::string_view(e.name)!=target->name)continue;
            auto otherNode=std::string_view(e.name)=="Gone Fishing"?0x286E9662u:0x8584206Eu;
            for(int offset:{48,72}){
                put(arr+offset,e.node);put(arr+120-offset,otherNode);
                assert(title({reader.poll(b)},"")==std::string("Mission: ")+e.name);
            }
        }
    }
    for(auto e:entries)if(*e.name){assert(titles.contains(e.name));++stages;}
    printf("PASS: %zu named stages, %zu titles, %zu script identifiers\n",
           stages,titles.size(),hashes.size());
    put(arr+48,0xE825169Cu);put(arr+72,0xFDB3F3ECu);
    assert(reader.poll(b)==1);
    put(dict+24,3u);
    put(arr+48,0xB2150F00u);put(arr+72,0x85AD5E13u);put(arr+96,0xDDE63EAEu);
    put(first+0x2b8,0x22B017C9u);
    assert(title({reader.poll(b)},"")=="Mission: Dubious Provenance");
    put(first+0x2b8,0x098C0329u);
    assert(title({reader.poll(b)},"")=="Mission: Dealer's Choice");
    put(first+0x2b8,0u);assert(reader.poll(b)==1);
    puts("PASS: three candidates, live mission switch and unknown script");
    put(dict+24,4u);put(arr+120,0x6BECA975u);
    assert(reader.poll(b)==1);
    for(auto hash:{0x54BCD37Du,0x557D0EB1u}){
        put(first+0x2b8,hash);
        assert(title({reader.poll(b)},"")=="Mission: Mami Knows Best");
    }
    put(first+0x2b8,0x098C0329u);
    assert(title({reader.poll(b)},"")=="Mission: Dealer's Choice");
    put(dict+24,1u);put(arr+48,0x6BECA975u);put(first+0x2b8,0u);
    assert(reader.poll(b)==1);
    put(first+0x2b8,0x557D0EB1u);
    assert(title({reader.poll(b)},"")=="Mission: Mami Knows Best");
    puts("PASS: Mami intro and main, four choices, switch, marker alone");
    put(dict+24,2u);
    put<uint16_t>(b+0x9df7860,0);
    put(arr+48,0x8584206eu);put(arr+72,0x286e9662u);
    put<int>(arr+64,-1);put(dict+36,1u);assert(reader.poll(b)==1);
    put<uint16_t>(b+0x9df7860,1);
    put(first+0x2b8,0x72E73A29u);
    assert(title({reader.poll(b)},"")=="Mission: Gone Fishing");
    put(arr+48,0x2AEA11A4u);put(first+0x2b8,0x3B87E6A5u);
    assert(reader.poll(b)==1);
    put(first+0x2bc,0x92C8EBB4u);
    assert(leisure::inspect(b).layout&&leisure::inspect(b).layout->flag==leisure::race);
    put(first+0x2b8,0x87478AB6u);
    assert(title({reader.poll(b)},"")=="Mission: Meet the Heders");
    put<BYTE>(runner+32,1);assert(!reader.poll(b));
    put<BYTE>(runner+32,0);put<BYTE>(ctl+56,1);assert(!reader.poll(b));
    put<BYTE>(ctl+56,0);put(dict+24,999999u);assert(!reader.poll(b));
    put(dict+24,2u);put(ctl+16,Addr{});assert(!reader.poll(b));
    puts("PASS: standalone player, ride, partner distance, group, story discovery, ambiguity, invalid data");
}
}
