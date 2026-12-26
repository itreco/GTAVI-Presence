// Included inside namespace presence, after the built-in activity formatter.
namespace cards {
using std::wstring;
inline wstring wide(const string& text){return wstring(winrt::to_hstring(text));}
inline string utf8(const wstring& text){return winrt::to_string(winrt::hstring(text));}
enum Id { pursuit,walk,ride,mission,robbery,race,miniGolf,range,pool,gym,flight,boat,pause,loading,other,count };
constexpr const wchar_t* names[]={L"Police Pursuit",L"Exploring",L"Driving",L"Story Mission",L"Store Robbery",L"Street Race",L"Mini Golf",L"Shooting Range",L"Pool",L"Gym",L"Aviation",L"Boating",L"Paused",L"Loading",L"Playing"};
constexpr const wchar_t* tokens[]={L"{activity}",L"{context}",L"{stars}",L"{vehicle}",L"{location}",L"{city}",L"{character}",L"{companion}",L"{mission}",L"{challenge}"};
constexpr auto classic="https://cdn.discordapp.com/app-icons/1445160676522856458/251322eb2a778edc62ecce8d791e3701.png?size=512";
constexpr const wchar_t* dividers[]={L" | ",L" · ",L" • ",L" — ",L" / ",L" "};
struct Template {wstring first=L"{activity}",second=L"{context}";bool enabled=true;bool operator==(const Template&) const=default;};
inline bool validArt(const wstring& url){
    if(url.size()>512||!url.starts_with(L"https://"))return false;
    auto end=url.find(L'/',8);
    if(end==wstring::npos||end+1>=url.size())return false;
    auto host=url.substr(8,end-8);
    if(host.find(L'.')==wstring::npos||host.front()==L'.'||host.back()==L'.'||host.find(L"..")!=wstring::npos)return false;
    for(auto ch:host)if(!iswalnum(ch)&&ch!=L'.'&&ch!=L'-')return false;
    for(auto ch:url)if(ch<=32||ch>=127||ch==34||ch==92||ch==L'#')return false;
    return true;
}
struct Design {
    std::array<Template,count> rows;
    int art=0,style=0,opacity=1,zoom=1,separator=1;
    int accent=0,anchorSide=0,colour=0xc493ff;
    wstring image;
    bool timer=true,motion=true;
    Design(){rows[pursuit]={L"Police Pursuit {stars}",L"{vehicle} | {location}"};}
};
// A character overrides only the Discord design. Menu and privacy stay shared.
inline void copyCard(Design& to,const Design& from){
    to.rows=from.rows;to.art=from.art;to.image=from.image;to.timer=from.timer;
    to.style=from.style;to.separator=from.separator;
}
inline bool sameCard(const Design& a,const Design& b){
    return a.rows==b.rows&&a.art==b.art&&a.image==b.image&&a.timer==b.timer&&a.style==b.style&&a.separator==b.separator;
}
// 0..2 are the legacy menu choices. New bindings use the low byte
// for the virtual key and the next three bits for Ctrl, Shift and Alt.
inline bool allowedKey(int code){
    int vk=code&255,m=code>>8;
    if(m<0||m>7||(m&4&&vk==VK_F4))return false;
    return (vk>=VK_F1&&vk<=VK_F24)||(vk>='0'&&vk<='9')||(vk>='A'&&vk<='Z')||
           (vk>=VK_NUMPAD0&&vk<=VK_DIVIDE)||vk==VK_INSERT||vk==VK_HOME||vk==VK_END||
           vk==VK_NEXT||vk==VK_PRIOR||vk==VK_SCROLL||vk==VK_PAUSE||vk==VK_OEM_3;
}
struct Prefs : Design {
    std::array<Design,2> personal;
    std::array<bool,2> separate{};
    int shortcut=0;
    bool location=true,vehicle=true,character=true,companion=true,spoilers=true,updatesOn=true;
    std::array<Design,3> slots;
    std::array<bool,3> used{};
};
inline void selectCard(Prefs& p,story::Lead lead){
    int i=lead==story::Lead::jason?0:lead==story::Lead::lucia?1:-1;
    if(i>=0&&p.separate[i])copyCard(p,p.personal[i]);
}
inline std::atomic<long long> sessionStart{};
inline View live{};
inline std::atomic<unsigned> liveVersion{};
inline std::mutex guard;
inline void setLive(const View& v){
    std::lock_guard lock(guard);
    if(live!=v||!liveVersion.load()){live=v;++liveVersion;}
}
inline View currentView(){std::lock_guard lock(guard);return live;}
inline Prefs saved;
inline std::atomic<unsigned> revision{};
inline std::atomic<bool> connected{};
inline Prefs snapshot(){std::lock_guard lock(guard);return saved;}
inline void commit(const Prefs& p){std::lock_guard lock(guard);saved=p;++revision;}
inline std::filesystem::path file(){
    wchar_t buf[32768];auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",buf,32768);
    if(!n||n>=32768)throw std::runtime_error("Settings path");
    return std::filesystem::path(buf)/L"GTAVIPresence"/L"appearance.json";
}
inline void designSettings(Design& p,JsonObject obj,bool writing){
    auto flag=[&](wstring k,bool& b){
        if(writing)obj.SetNamedValue(k,JsonValue::CreateBooleanValue(b));
        else b=obj.GetNamedBoolean(k,b);
    };
    auto choice=[&](wstring k,int& value,int max){
        if(writing)obj.SetNamedValue(k,JsonValue::CreateNumberValue(value));
        else value=int(std::clamp(obj.GetNamedNumber(k,value),0.,double(max)));
    };
    choice(L"logo",p.art,3);
    if(writing)obj.SetNamedValue(L"image",JsonValue::CreateStringValue(p.image));
    else {
        p.image=wstring(obj.GetNamedString(L"image",L""));
        if(!p.image.empty()&&!validArt(p.image))throw std::runtime_error("Invalid image URL");
        if(p.art==3&&p.image.empty())p.art=0;
    }
    choice(L"stars",p.style,2);choice(L"opacity",p.opacity,2);
    choice(L"size",p.zoom,2);choice(L"separator",p.separator,5);
    choice(L"colour",p.colour,0xffffff);choice(L"accent",p.accent,6);choice(L"anchor",p.anchorSide,2);
    flag(L"motion",p.motion);flag(L"timer",p.timer);
    for(int i=0;i<count;++i){
        auto& t=p.rows[i];wstring k=names[i];
        flag(k+L".show",t.enabled);
        auto line=[&](wstring key,wstring& value){
            if(writing)obj.SetNamedValue(key,JsonValue::CreateStringValue(value));
            else {wstring v(obj.GetNamedString(key,winrt::hstring(value)));if(v.size()<=128&&v.find_first_of(L"\r\n")==wstring::npos)value=v;}
        };
        line(k+L".1",t.first);line(k+L".2",t.second);
    }
}
inline string exportDesign(Design design){
    // Only share artwork currently in use. Visibility belongs to the recipient.
    if(design.art!=3)design.image.clear();
    for(auto& row:design.rows)row.enabled=true;
    JsonObject obj;designSettings(design,obj,true);
    obj.SetNamedValue(L"format",JsonValue::CreateStringValue(L"GTAVI-Presence/1"));
    return winrt::to_string(obj.Stringify());
}
inline Design importDesign(const string& data){
    if(data.empty()||data.size()>65536)throw std::runtime_error("Preset size");
    auto obj=JsonObject::Parse(winrt::to_hstring(data));
    if(obj.GetNamedString(L"format",L"")!=L"GTAVI-Presence/1"||!obj.HasKey(L"logo"))throw std::runtime_error("Preset format");
    Design imported;designSettings(imported,obj,false);
    return imported;
}
inline void settings(Prefs& p,JsonObject obj,bool writing){
    designSettings(p,obj,writing);
    auto flag=[&](wstring k,bool& v){
        if(writing)obj.SetNamedValue(k,JsonValue::CreateBooleanValue(v));
        else v=obj.GetNamedBoolean(k,v);
    };
    if(writing)obj.SetNamedValue(L"shortcut",JsonValue::CreateNumberValue(p.shortcut));
    else {
        int value=int(std::clamp(obj.GetNamedNumber(L"shortcut",0.),0.,2047.));
        p.shortcut=value<=2||allowedKey(value)?value:0;
    }
    flag(L"location",p.location);flag(L"vehicle",p.vehicle);
    flag(L"character",p.character);flag(L"companion",p.companion);flag(L"missionTitles",p.spoilers);flag(L"updates",p.updatesOn);
    for(int i=0;i<2;++i){
        auto key=i?L"lucia":L"jason";
        if(writing&&p.separate[i]){
            JsonObject objCard;designSettings(p.personal[i],objCard,true);obj.SetNamedValue(key,objCard);
        }else if(!writing&&obj.HasKey(key)){
            designSettings(p.personal[i],obj.GetNamedObject(key),false);p.separate[i]=true;
        }
    }
    for(int i=0;i<3;i++){
        auto key=L"preset"+std::to_wstring(i+1);
        if(writing&&p.used[i]){
            JsonObject slot;designSettings(p.slots[i],slot,true);obj.SetNamedValue(key,slot);
        }else if(!writing&&obj.HasKey(key)){
            designSettings(p.slots[i],obj.GetNamedObject(key),false);p.used[i]=true;
        }
    }
}
inline bool persist(Prefs p){
    try{
        JsonObject obj;settings(p,obj,true);
        auto path=file();std::filesystem::create_directories(path.parent_path());
        auto tmp=path;tmp+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
        auto bytes=winrt::to_string(obj.Stringify());
        std::ofstream out(tmp,std::ios::binary);
        out.write(bytes.data(),bytes.size());out.close();
        if(!out||!MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){DeleteFileW(tmp.c_str());return false;}
        commit(p);return true;
    }catch(...){return false;}
}
inline void load(){
    try{
        auto path=file();if(!std::filesystem::exists(path)||std::filesystem::file_size(path)>524288)return;
        std::ifstream in(path,std::ios::binary);
        string s((std::istreambuf_iterator<char>(in)),{});
        Prefs p;settings(p,JsonObject::Parse(winrt::to_hstring(s)),false);commit(p);
    }catch(...){report("Unable to load menu settings.");}
}
inline Id category(const View& v){
    if(v.scene==Scene::paused)return pause;
    if(v.scene==Scene::loading)return loading;
    if(v.action!=leisure::Action::none)return Id(int(robbery)+int(v.action)-1);
    if(v.info.mission)return mission;
    if(v.stars)return pursuit;
    if(v.scene==Scene::foot)return walk;
    if(v.scene!=Scene::vehicle)return other;
    auto m=v.trip.vehicle;
    if(m&&m->kind==travel::Kind::air)return flight;
    if(m&&m->kind==travel::Kind::boat)return boat;
    return ride;
}
// Filter only the picker. Saved templates are always round-tripped intact.
inline bool offered(int id,int k,const Prefs& p){
    if(k==0)return true;
    if(id==loading)return false;
    switch(k){
    case 1:return true;
    case 2:return p.style!=2&&(id==pursuit||id==mission||(id>=robbery&&id<=gym));
    case 3:return p.vehicle&&(id==pursuit||id==mission||id==ride||id==race||id==flight||id==boat);
    case 4:case 5:return p.location;
    case 6:return p.character;
    case 7:return p.character&&p.companion;
    case 8:return id==mission&&p.spoilers;
    case 9:return p.location&&(id==range||id==miniGolf||id==race);
    default:return false;
    }
}
inline bool dividerAt(const wstring& text,size_t i){
    if(i>=text.size())return false;
    if(wcschr(L"|·•—",text[i]))return true;
    // A slash in a word, date or URL is literal.
    return text[i]==L'/'&&(i==0||text[i-1]==L' '||text[i-1]==L'}')&&
           (i+1==text.size()||text[i+1]==L' '||text[i+1]==L'{');
}
inline wstring trim(wstring s){
    auto first=s.find_first_not_of(L" |·•—\t");
    return first==wstring::npos?L"":s.substr(first,s.find_last_not_of(L" |·•—\t")-first+1);
}
inline wstring expand(const wstring& text,const std::array<wstring,10>& fields){
    wstring result;
    for(size_t i=0;i<text.size();){
        bool matched=false;
        if(text[i]==L'{')for(int k=0;k<10;++k){
            auto n=wcslen(tokens[k]);
            if(text.compare(i,n,tokens[k])==0){result+=fields[k];i+=n;matched=true;break;}
        }
        if(!matched){
            if(text[i]==L'/'&&dividerAt(text,i))result+=L" / ";
            else result+=text[i];
            ++i;
        }
    }
    // Drop orphaned dividers when a private or unavailable field expands to nothing.
    wstring clean,pending;
    for(size_t i=0;i<result.size();++i){
        wchar_t ch=result[i];
        if(ch==L' '||ch==L'\t'){if(!clean.empty()&&pending.empty())pending=L" ";continue;}
        if(dividerAt(result,i)){
            if(!clean.empty()&&pending.size()<2)pending=wstring(L" ")+ch+L" ";
            continue;
        }
        clean+=pending;pending.clear();clean+=ch;
    }
    result=std::move(clean);
    while(result.size()>1&&utf8(result).size()>128){
        result.pop_back();
        if(!result.empty()&&IS_HIGH_SURROGATE(result.back()))result.pop_back();
    }
    // The byte limit can also leave a divider at the end of a line.
    while(!result.empty()&&(result.back()==L' '||dividerAt(result,result.size()-1)))result.pop_back();
    return result;
}
struct Text {wstring first,second;};
inline Text render(View v,const Prefs& p){
    auto id=category(v);auto& row=p.rows[id];
    if(!row.enabled)return {L"Playing Grand Theft Auto VI",L""};
    if(!p.location){v.trip.area=nullptr;v.layout=nullptr;}
    if(!p.vehicle)v.trip.vehicle=nullptr;
    if(!p.companion)v.info.together=false;
    if(!p.character)v.info.lead=story::Lead::unknown;
    if(v.info.mission&&!p.spoilers)v.info.mission=1;
    auto normal=builtin(v);
    auto desc=wide(normal.first),state=wide(normal.second);
    wstring stars(v.stars,L'★');
    if(p.style!=0&&!stars.empty()){
        wstring replacement=p.style==1?wstring(v.stars,L'☆'):L"";
        if(desc.ends_with(stars)){desc.resize(desc.size()-stars.size());desc+=replacement;}
        stars=replacement;
    }
    auto who=v.info.lead;
    wstring character=who==story::Lead::jason?L"Jason":who==story::Lead::lucia?L"Lucia":L"";
    wstring partner=character.empty()||!v.info.together?L"":character==L"Jason"?L"Lucia":L"Jason";
    auto m=v.trip.vehicle;auto a=v.trip.area;
    wstring model=m?wide(m->title):v.scene==Scene::foot?L"On Foot":L"";
    if(model.size()>7&&model.ends_with(L")")&&model[model.size()-6]==L'(')model.resize(model.size()-7);
    std::array<wstring,10> fields{desc,state,stars,model,a?wide(a->name):L"",a&&a->locality?wide(a->locality):L"",character,partner,
        v.info.mission?desc:L"",v.layout?wide(v.layout->label):L""};
    auto first=expand(row.first,fields),second=expand(row.second,fields);
    if(first.size()<2)first=L"Playing Grand Theft Auto VI";
    if(second.size()<2)second.clear();
    return {first,second};
}
inline View example(int id){
    static const travel::Model car{1,"Elegy",travel::Kind::car},air{2,"Maverick",travel::Kind::air},yacht{3,"Dinghy",travel::Kind::boat};
    static const travel::Area beach{"Ocean Beach",false,"Vice City"};
    static const leisure::Layout challenge{1,leisure::range,"Target Practice","Vice City"};
    View v{};v.scene=Scene::foot;v.trip.area=&beach;v.info.lead=story::Lead::lucia;
    if(id==pursuit||id==ride||id==race||id==flight||id==boat){
        v.scene=Scene::vehicle;v.trip.vehicle=id==flight?&air:id==boat?&yacht:&car;
    }
    if(id==pursuit)v.stars=3;
    if(id==mission)v.info.mission=1;
    if(id>=robbery&&id<=gym)v.action=leisure::Action(1+id-robbery);
    if(id==range)v.layout=&challenge;
    if(id==pause)v.scene=Scene::paused;
    if(id==other)v.scene=Scene::playing;
    if(id==loading){v={};v.scene=Scene::loading;}
    return v;
}
}
inline string quotedText(const std::wstring& s){
    return winrt::to_string(JsonValue::CreateStringValue(s).Stringify());
}
string activity(DWORD pid,long long start,View current,bool artwork=true,unsigned seq=0){
    auto p=cards::snapshot();cards::selectCard(p,current.info.lead);
    auto text=cards::render(current,p);
    string data=R"({"cmd":"SET_ACTIVITY","args":{"pid":)"+std::to_string(pid)+R"(,"activity":{"type":0,"name":"Grand Theft Auto VI","details":)"+quotedText(text.first);
    if(!text.second.empty())data+=",\"state\":"+quotedText(text.second);
    if(artwork&&p.art!=2){
        auto image=p.art==3&&cards::validArt(p.image)?p.image:cards::wide(p.art==1?cards::classic:logo);
        data+=string(R"(,"assets":{"large_image":)")+quotedText(image)+R"(,"large_text":"Grand Theft Auto VI"})";
    }
    if(p.timer)data+=",\"timestamps\":{\"start\":"+std::to_string(start)+"}";
    return data+R"(}},"nonce":"gtavi-)"+std::to_string(seq)+R"("})";
}
