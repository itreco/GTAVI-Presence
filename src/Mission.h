#pragma once
#include <unordered_set>
namespace story {
// The script GC moves objects. Recheck the controller, runner and store on
// every observation. Discard incomplete snapshots instead of retaining a title.
class MissionReader {
    static constexpr Addr mask=0x00ffffffffffffffull;
    static constexpr uint32_t runtime=0x08d17348,storyProgram=0x17ca1d94;
    static constexpr unsigned controllerType=17881;
    static bool aligned(Addr p){return p>=65536&&p<0x800000000000ull&&!(p&7);}
    static Addr typeOf(Addr object){return ptr(object)&mask;}
    static Addr types(Addr record,uint32_t program,unsigned index){
        if(!aligned(record)||word(record+0x1c)!=index)return 0;
        Addr owner=ptr(record+0x50);
        if(!owner||word(owner+0x10)!=program)return 0;
        auto table=ptr(owner+0x30);
        return table&&record==table+0x88ull*index?table:0;
    }
    struct Handles {
        Addr runner{},context{},dict{};
        bool operator==(const Handles&)const=default;
    };
    static Handles validate(Addr controller){
        auto table=types(typeOf(controller),runtime,controllerType);
        if(!table)return {};
        auto matches=[&](Addr object,unsigned index){
            return object&&typeOf(object)==table+0x88ull*index;
        };
        auto runner=ptr(controller+16),context=ptr(runner+8);
        if(!matches(ptr(controller+8),3830)||!matches(runner,15749)||
           !matches(context,19552)||!matches(ptr(context+16),14843)||
           !types(typeOf(ptr(controller+32)),storyProgram,3869))return {};
        auto dict=ptr(context+24);
        if(!dict||word(typeOf(dict)+0x34)!=0x8000004a)return {};
        return {runner,context,dict};
    }
    Addr controller{},record{},cursor{},allocation{};
    unsigned space{};
    ULONGLONG nextTry{};
    std::vector<Addr> chunk;
    std::unordered_set<Addr> examined;
    static constexpr unsigned roots[]={0xabce1e8,0xabce178};
    void advance(){
        ++space;cursor=allocation=0;
        if(space==2){
            space=0;record=0;examined.clear();nextTry=GetTickCount64()+8000;
        }
    }
    // Only the two VM arenas belonging to this build. Search incrementally
    // until a typed controller is found, then use its validated reference.
    Addr locate(Addr base){
        if(GetTickCount64()<nextTry)return 0;
        auto until=GetTickCount64()+12;
        size_t budget=16*1024*1024;
        MEMORY_BASIC_INFORMATION region{};
        while(budget && GetTickCount64()<=until){
            if(!cursor){
                auto root=ptr(base+roots[space]);
                if(!root||!VirtualQuery(reinterpret_cast<void*>(root),&region,sizeof region)){advance();return 0;}
                cursor=allocation=reinterpret_cast<Addr>(region.AllocationBase);
            }
            if(!allocation||cursor-allocation>=0x40000000||
               !VirtualQuery(reinterpret_cast<void*>(cursor),&region,sizeof region)||
               reinterpret_cast<Addr>(region.AllocationBase)!=allocation){advance();return 0;}
            auto end=reinterpret_cast<Addr>(region.BaseAddress)+region.RegionSize;
            if(end<=cursor){advance();return 0;}
            if(region.State!=MEM_COMMIT||!(region.Protect&(PAGE_READWRITE|PAGE_EXECUTE_READWRITE))||
               (region.Protect&PAGE_GUARD)){cursor=end;continue;}
            size_t n=std::min<size_t>(end-cursor,256*1024);
            auto pos=cursor;cursor+=n;budget-=std::min(budget,n);
            chunk.resize((n+7)/8);
            if(!copy(pos,chunk.data(),n))continue;
            for(size_t i=0;i<n/8;++i){
                Addr header=chunk[i]&mask;
                if(record&&record!=header)continue;
                if(!record){
                    if(!aligned(header))continue;
                    // Controller fields +8,+16,+32 point to managed objects.
                    if(i+4<n/8 && (!aligned(chunk[i+1])||!aligned(chunk[i+2])||!aligned(chunk[i+4])))continue;
                    if(examined.size()>=65536)examined.clear();
                    if(!examined.insert(header).second)continue;
                    if(!types(header,runtime,controllerType))continue;
                    record=header;
                }
                if(validate(pos+i*8).dict){
                    auto found=pos+i*8;
                    examined.clear();space=0;cursor=allocation=record=0;
                    return found;
                }
            }
        }
        return 0;
    }
    // Build 1.0.2.1 only. A held story runner may list several available
    // missions. Only break a tie when a single live script family agrees.
    static uint16_t resolveScripts(Addr base,const std::vector<uint32_t>& ids){
        struct Link {uint32_t script,node;};
        static constexpr Link links[]={
#include "MissionScripts.inc"
        };
        uint16_t pick=0;
        bool ok=liveScripts(base,[&](uint32_t hash,bool& matched,const auto&){
            for(auto link:links){
                if(link.script!=hash)continue;
                matched=true;
                for(uint16_t i=0;i<std::size(entries);++i){
                    if(entries[i].node!=link.node)continue;
                    if(pick&&std::string_view(entries[pick-2].name)!=entries[i].name)return false;
                    pick=uint16_t(i+2);
                }
            }
            return true;
        });
        if(!ok||!pick)return 1;
        // Different stages of a mission can have different node IDs.
        for(auto& entry:entries)
            if(std::string_view(entry.name)==entries[pick-2].name&&
               std::find(ids.begin(),ids.end(),entry.node)!=ids.end())return pick;
        return 1;
    }
public:
    // Read the existing script pool once per sample. Recheck matching slots
    // to discard threads that stopped or were recycled while we read them.
    template<class Visitor> static bool liveScripts(Addr base,Visitor visit){
        const Addr pool=base+0x9df7858, table=ptr(pool);
        const auto count=field<uint16_t>(pool+8);
        if(!aligned(table)||!count||count>2048)return false;
        std::vector<Addr> threads(count);
        if(!copy(table,threads.data(),threads.size()*sizeof(Addr)))return false;
        for(auto thread:threads){
            if(!thread)continue;
            if(!aligned(thread))return false;
            struct Slot {uint32_t hash; BYTE gap[0x88]; BYTE state,pad[3]; uint32_t id;};
            static_assert(offsetof(Slot,id)==0x90);
            Slot slot{};
            if(!copy(thread+0x2b8,&slot,sizeof slot))return false;
            if(!slot.id||slot.state>3)continue;
            bool matched=false;
            if(!visit(slot.hash,matched,slot.gap))return false;
            if(!matched)continue;
            if(word(thread+0x348)!=slot.id||word(thread+0x2b8)!=slot.hash||
               field<BYTE>(thread+0x344,255)>3)return false;
        }
        return ptr(pool)==table&&field<uint16_t>(pool+8)==count;
    }
    static uint16_t missionAt(Addr ctl,Addr base){
        auto h=validate(ctl);
        if(!h.dict || field<BYTE>(ctl+56,1)||field<BYTE>(h.runner+32,1))return 0;
        auto arr=ptr(h.dict+16);
        auto count=word(h.dict+24),free=word(h.dict+36);
        auto stride=word(arr+16);
        if(!arr||!count||count>4096||free>=count||stride<16||stride>64)return 0;
        std::vector<BYTE> rows(count*stride);
        if(!copy(arr+40,rows.data(),rows.size()))return 0;
        std::vector<uint32_t> ids;
        for(unsigned i=0;i<count;++i){
            auto row=rows.data()+stride*i;
            int32_t hash;uint32_t id;
            std::memcpy(&hash,row,4);std::memcpy(&id,row+8,4);
            if(hash>=0)ids.push_back(id);
        }
        if(ids.size()!=count-free||validate(ctl)!=h||ptr(h.dict+16)!=arr||
           word(h.dict+24)!=count||field<BYTE>(h.runner+32,1)||field<BYTE>(ctl+56,1))return 0;
        // A held runner with active story nodes is evidence for a mission,
        // not proof of which selectable node the player chose.
        int size=static_cast<int>(ids.size());
        auto pick=selectMission({TRUE,FALSE,FALSE,size},ids.data(),size);
        // Even a single recognizable node may only be an available mission.
        if(!pick)return 0;
        auto resolved=resolveScripts(base,ids);
        if(validate(ctl)!=h||ptr(h.dict+16)!=arr||word(h.dict+24)!=count||
           word(h.dict+36)!=free||field<BYTE>(h.runner+32,1)||field<BYTE>(ctl+56,1))return 0;
        return resolved;
    }
    uint16_t poll(Addr base){
        if(controller&&!validate(controller).dict)controller=0;
        if(!controller)controller=locate(base);
        return controller?missionAt(controller,base):0;
    }
};
inline Info read(Addr base){
    if(!supported(base))return {};
    auto result=Players{base}.snapshot();
    static MissionReader reader;
    if(ptr(base+0xab56e38))result.mission=reader.poll(base);
    return result;
}
}
