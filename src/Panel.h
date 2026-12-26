#pragma once
#include <objidl.h>
#include <commdlg.h>
#pragma comment(lib,"comdlg32.lib")
#include <gdiplus.h>

#include <windowsx.h>
#include <shlwapi.h>
#include <functional>
#include <chrono>
#include <cmath>
#include <emmintrin.h>
#pragma comment(lib,"gdiplus.lib")

#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")
#pragma comment(lib,"shlwapi.lib")

namespace panel {
using namespace Gdiplus;
using namespace presence::cards;
using std::wstring;
using std::to_wstring;
constexpr UINT white=0xfffcfaff,gray=0xffb3b3c5,mint=0xff65e4af;
constexpr int width=830,height=750;
struct Picture {

    std::unique_ptr<Bitmap> bmp;
    void load(HMODULE m,int id){
        auto res=FindResourceW(m,MAKEINTRESOURCEW(id),MAKEINTRESOURCEW(10));
        if(!res)return;
        auto stream=SHCreateMemStream((const BYTE*)LockResource(LoadResource(m,res)),SizeofResource(m,res));
        if(!stream)return;
        struct ReleaseStream {IStream* ptr; ~ReleaseStream(){ptr->Release();}} release{stream};
        // Decode and downsample the source art just once per session.
        Bitmap source(stream);
        if(source.GetLastStatus()!=Ok)return;
        bool sunset=id==104;
        bmp=std::make_unique<Bitmap>(256,sunset?205:256,PixelFormat32bppPARGB);
        Graphics g(bmp.get());g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.Clear(Color(0,0,0,0));
        if(sunset)g.DrawImage(&source,Rect(0,0,256,205),310,520,1140,885,UnitPixel);
        else g.DrawImage(&source,Rect(0,0,256,256));
    }

};
struct Canvas {
    Graphics& g;
    FontFamily regular{L"Segoe UI"},medium{L"Segoe UI Semibold"},icons{L"Segoe Fluent Icons"};
    const FontFamily* body;
    explicit Canvas(Graphics& gfx):g(gfx),body(medium.IsAvailable()&&medium.IsStyleAvailable(FontStyleRegular)?&medium:&regular){
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    }
    void box(float x,float y,float w,float h,float r,UINT fill,UINT edge=0,float thickness=1){
        GraphicsPath path;
        if(r>0){
            float d=r*2;
            path.AddArc(x,y,d,d,180,90);path.AddArc(x+w-d,y,d,d,270,90);
            path.AddArc(x+w-d,y+h-d,d,d,0,90);path.AddArc(x,y+h-d,d,d,90,90);
            path.CloseFigure();
        }else path.AddRectangle(RectF(x,y,w,h));
        if(fill){SolidBrush b(fill);g.FillPath(&b,&path);}
        if(edge){Pen p(edge,thickness);g.DrawPath(&p,&path);}
    }
    void wash(float x,float y,float w,float h,float r,UINT start,UINT end,float angle){
        GraphicsPath path;float d=r*2;
        path.AddArc(x,y,d,d,180,90);path.AddArc(x+w-d,y,d,d,270,90);
        path.AddArc(x+w-d,y+h-d,d,d,0,90);path.AddArc(x,y+h-d,d,d,90,90);path.CloseFigure();
        LinearGradientBrush brush(RectF(x,y,w,h),Color(start),Color(end),angle);
        g.FillPath(&brush,&path);
    }
    void line(float x,float y,float x2,float y2,UINT color,float weight=1){
        Pen p(color,weight);p.SetLineCap(LineCapRound,LineCapRound,DashCapRound);g.DrawLine(&p,x,y,x2,y2);
    }
    float measure(const wstring& s,float size){
        if(s.empty())return 0;
        Font font(body,size,FontStyleRegular,UnitPixel);
        StringFormat fmt(StringFormat::GenericTypographic());
        fmt.SetFormatFlags(fmt.GetFormatFlags()|StringFormatFlagsMeasureTrailingSpaces|StringFormatFlagsNoWrap);
        RectF r;g.MeasureString(s.c_str(),int(s.size()),&font,PointF{0,0},&fmt,&r);return r.Width;
    }
    void text(const wstring& s,float x,float y,float size,UINT col=white,bool bold=false,float w=740,int align=0,bool icon=false){
        if(s.empty())return;
        Font font(icon?&icons:bold?&regular:body,size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
        StringFormat fmt(StringFormat::GenericTypographic());
        fmt.SetAlignment(StringAlignment(align));fmt.SetLineAlignment(StringAlignmentCenter);
        fmt.SetFormatFlags(StringFormatFlagsNoWrap|StringFormatFlagsMeasureTrailingSpaces);
        fmt.SetTrimming(StringTrimmingEllipsisCharacter);
        SolidBrush ink(col);g.DrawString(s.c_str(),int(s.size()),&font,RectF(x,y-23,w,46),&fmt,&ink);
    }
    void symbol(wchar_t ch,float x,float y,UINT col,int size=21){
        text(wstring(1,ch),x-20,y,float(size),col,false,40,1,true);
    }
};
struct Hit{RectF area;int code;};
struct Menu {
    HWND wnd{},owner{},edit{};
    HMODULE module{};
    updates::State lastState=updates::State::idle;
    DWORD anchor=0;
    ULONGLONG nextBlink=0;
    bool binding=false;
    int ignoreKey=0;
    static int mods(){
        return ((GetKeyState(VK_CONTROL)&0x8000)?256:0)|((GetKeyState(VK_SHIFT)&0x8000)?512:0)|
               ((GetKeyState(VK_MENU)&0x8000)?1024:0);
    }
    static wstring keyName(int code){
        if(code<=2)return code==0?L"F12  /  Ctrl + P":code==1?L"Ctrl + P":L"Ctrl + M";
        wstring name;
        if(code&256)name+=L"Ctrl + ";
        if(code&512)name+=L"Shift + ";
        if(code&1024)name+=L"Alt + ";
        int vk=code&255;
        if(vk>=VK_F1&&vk<=VK_F24)return name+L"F"+to_wstring(vk-VK_F1+1);
        wchar_t buf[80]{};
        UINT scan=MapVirtualKeyW(vk,MAPVK_VK_TO_VSC_EX);
        if(GetKeyNameTextW(LONG((scan&255)<<16)|((scan&0xff00)?1<<24:0),buf,80))return name+buf;
        return name+L"Key "+to_wstring(vk);
    }
    template<class Down> static bool pressedKey(int code,Down down,bool editing){
        if(down(VK_CONTROL)&&down('P'))return true;
        if(code<=2)return code==0?down(VK_F12):code==2&&down(VK_CONTROL)&&down('M');
        int vk=code&255;
        if(editing&&!(vk>=VK_F1&&vk<=VK_F24))return false;
        return down(vk)&&bool(code&256)==down(VK_CONTROL)&&bool(code&512)==down(VK_SHIFT)&&bool(code&1024)==down(VK_MENU);
    }
    Prefs draft;
    Design shared;
    int profile=0;
    bool personalised()const{
        return profile&&(draft.separate[profile-1]||!sameCard(shared,draft));
    }
    // The editor works on one design. Put the shared values back at the root before saving.
    Prefs staged()const{
        Prefs result=draft;
        if(profile){
            result.separate[profile-1]=personalised();
            if(personalised())copyCard(result.personal[profile-1],draft);
            copyCard(result,shared);
        }
        return result;
    }
    void changeProfile(int next){
        focus(-1);popup=0;previewLive=false;confirmSlot=-1;
        draft=staged();profile=next;copyCard(shared,draft);
        if(profile&&draft.separate[profile-1])copyCard(draft,draft.personal[profile-1]);
    }
    void useShared(){
        if(profile){copyCard(draft,shared);draft.separate[profile-1]=false;dirty=true;message(L"Using the shared design");}
    }
    UINT colour()const{return draft.accent==6?0xff000000u|UINT(draft.colour):palette[draft.accent];}
    static UINT ink(UINT rgb){
        return GetRValue(rgb)*114+GetGValue(rgb)*587+GetBValue(rgb)*299>149000?0xff12111d:0xfffafaff;
    }
    COLORREF swatches[16]{};
    void chooseAccent(){
        CHOOSECOLORW cc{};cc.lStructSize=sizeof(cc);
        cc.hwndOwner=wnd;cc.lpCustColors=swatches;cc.Flags=CC_FULLOPEN|CC_RGBINIT|CC_SOLIDCOLOR;
        UINT rgb=colour();cc.rgbResult=RGB(GetBValue(rgb),GetGValue(rgb),GetRValue(rgb));
        if(ChooseColorW(&cc)){
            draft.colour=RGB(GetBValue(cc.rgbResult),GetGValue(cc.rgbResult),GetRValue(cc.rgbResult));
            draft.accent=6;dirty=true;until=0;
        }
    }
    bool pasteArt(){
        if(!OpenClipboard(wnd))return false;
        struct ClipboardClose{~ClipboardClose(){CloseClipboard();}} close;
        HANDLE data=GetClipboardData(CF_UNICODETEXT);
        if(!data)return false;
        auto capacity=std::min<size_t>(GlobalSize(data)/sizeof(wchar_t),513);
        auto ptr=static_cast<const wchar_t*>(GlobalLock(data));
        if(!ptr)return false;
        size_t n=wcsnlen_s(ptr,capacity);
        wchar_t url[513]{};
        if(n<capacity)std::copy_n(ptr,n,url);
        GlobalUnlock(data);
        if(!validArt(url))return false;
        draft.image=url;draft.art=3;dirty=true;return true;
    }
    void loadLook(const Design& look){
        auto previous=draft.rows;
        static_cast<Design&>(draft)=look;
        for(int i=0;i<int(count);++i)draft.rows[i].enabled=previous[i].enabled;
        if(owner)fit(true);
        dirty=true;
    }
    void transfer(bool save){
        wchar_t name[32768]{};
        if(save)wcscpy_s(name,L"GTAVI Presence.json");
        OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=wnd;
        of.lpstrFilter=L"Presence design (*.json)\0*.json\0";of.lpstrDefExt=L"json";
        of.lpstrFile=name;of.nMaxFile=DWORD(std::size(name));
        of.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY|
            (save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
        if(!(save?GetSaveFileNameW(&of):GetOpenFileNameW(&of))){
            if(CommDlgExtendedError())message(L"Could not open the file picker");
            return;
        }
        try{
            std::filesystem::path path(name);
            if(_wcsicmp(path.extension().c_str(),L".json")||!_wcsicmp(path.c_str(),file().c_str())||
                (std::filesystem::exists(file())&&std::filesystem::exists(path)&&std::filesystem::equivalent(path,file()))){
                message(L"Choose a separate .json file");return;
            }
            if(save){
                auto data=exportDesign(draft);
                std::ofstream out(path,std::ios::binary);
                out.write(data.data(),data.size());out.close();
                message(out?L"Design exported":L"Export failed");
            }else{
                auto bytes=std::filesystem::file_size(path);
                if(!bytes||bytes>65536){message(L"Invalid preset size");return;}
                std::ifstream in(path,std::ios::binary);
                std::string data(size_t(bytes),'\0');
                if(!in.read(data.data(),data.size())){message(L"Could not read preset");return;}
                auto look=importDesign(data);
                loadLook(look);previewLive=false;
                message(look.art==3?L"Review image URL before applying":L"Imported · Apply to keep");
            }
        }catch(...){message(save?L"Export failed":L"Invalid preset");}
    }
    static constexpr UINT palette[]={0xffc493ff,0xff80d4ff,0xff74ebc2,0xffffb587,0xffff91be,0xffebedf4};
    UINT accent=palette[0];
    UINT tint(UINT alpha)const{return (accent&0xffffff)|(alpha<<24);}
    bool menuStyle=false,closing=false;
    int restingY=0,displacement=0;
    BYTE opacity=255,fadeFrom=255;
    int startY=0;
    static ULONGLONG clockMs(){
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    ULONGLONG slideStart=0,nextFrame=0,lastClock=0;
    wstring measured;
    float measuredScale=0;
    bool previewLive=false;
    unsigned seenLive=0;
    int confirmSlot=-1;
    ULONGLONG confirmUntil=0;
    int fromTab=1;
    ULONGLONG transition=0;
    Picture pics[2];
    int tab=1,id=pursuit,popup=0,active=-1,hover=-1,press=-1;
    int x=0,y=0,w=830,h=750;
    float scale=1,offset=0;
    bool open=false,dragging=false,blink=true,dirty=false,online=false,selecting=false;
    RECT bounds{};
    struct Surface {
        HDC dc{};
        HBITMAP bitmap{};
        HGDIOBJ prior{};
        void* pixels{};
        int widthPx=0,heightPx=0;
        void reset(){
            if(prior)SelectObject(dc,prior);
            if(bitmap)DeleteObject(bitmap);
            if(dc)DeleteDC(dc);
            dc=nullptr;bitmap=nullptr;prior=nullptr;pixels=nullptr;
        }
        ~Surface(){reset();}
        bool resize(int w,int h){
            if(bitmap&&widthPx==w&&heightPx==h)return true;
            reset();
            dc=CreateCompatibleDC(nullptr);
            if(!dc)return false;
            BITMAPINFO bi{};auto& hdr=bi.bmiHeader;
            hdr.biSize=sizeof(hdr);hdr.biWidth=w;hdr.biHeight=-h;hdr.biPlanes=1;
            hdr.biBitCount=32;hdr.biCompression=BI_RGB;
            bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
            if(!bitmap){reset();return false;}
            prior=SelectObject(dc,bitmap);widthPx=w;heightPx=h;
            return true;
        }
    } cached;
    // CPU-only 2x raster for small type. Only the final native-size DIB is presented.
    std::vector<BYTE> smooth;
    void resolve(){
        auto out=static_cast<BYTE*>(cached.pixels);
        for(int row=0;row<h;row++){
            auto upper=smooth.data()+size_t(row)*w*16;
            auto lower=upper+w*8;
            int i=0;
            for(;i+1<w;i+=2){
                auto a=_mm_loadu_si128(reinterpret_cast<const __m128i*>(upper+i*8));
                auto b=_mm_loadu_si128(reinterpret_cast<const __m128i*>(lower+i*8));
                auto vertical=_mm_avg_epu8(a,b);
                auto avg=_mm_avg_epu8(vertical,_mm_srli_si128(vertical,4));
                auto pair=_mm_shuffle_epi32(avg,_MM_SHUFFLE(2,0,2,0));
                _mm_storel_epi64(reinterpret_cast<__m128i*>(out+i*4),pair);
            }
            if(i<w)for(int k=i*8;k<i*8+4;k++)
                out[i*4+k%4]=BYTE((upper[k]+upper[k+4]+lower[k]+lower[k+4]+2)/4);
            out+=w*4;
        }
    }
#ifdef PRESENCE_TEST
    unsigned renders=0;
#endif
    std::vector<Hit> hits;
    wstring note;
    ULONGLONG until=0;
    std::vector<std::pair<float,int>> positions;
    void init(HMODULE m){module=m;}
    wstring& field(int i){return i==0?draft.rows[id].first:draft.rows[id].second;}
    int hit(float a,float b)const{
        for(auto it=hits.rbegin();it!=hits.rend();++it)if(it->area.Contains(a,b))return it->code;
        return -1;
    }
    void zone(float a,float b,float c,float d,int code){hits.push_back({RectF(a,b,c,d),code});}
    struct Chip {int line;size_t start,length;float left,right;};
    std::vector<Chip> chips;
    int grabbed=-1,dropLine=-1,dropSlot=-1;
    float downX=0,downY=0;
    bool movingChip=false;
    int chipAt(float a,float b)const{
        if(popup||tab!=1||a<67||a>715)return -1;
        for(int i=0;i<int(chips.size());++i){
            const auto& c=chips[i];
            if(a>=c.left&&a<c.right&&std::abs(b-(306+85*c.line))<=20)return i;
        }
        return -1;
    }
    void cancelChip(){
        grabbed=dropLine=dropSlot=-1;movingChip=false;
    }
    void aimChip(float a,float b){
        if(grabbed<0||grabbed>=int(chips.size()))return;
        if(!movingChip&&std::abs(a-downX)<5&&std::abs(b-downY)<5)return;
        int line=(a<49||a>722)?-1:(b>=274&&b<=339)?0:(b>=359&&b<=424)?1:-1;
        int slot=0;
        for(auto& c:chips)if(c.line==line&&a>=(c.left+c.right)*.5f)++slot;
        if(movingChip&&dropLine==line&&dropSlot==slot)return;
        movingChip=true;dropLine=line;dropSlot=slot;paint();
    }
    void moveChip(){
        if(!movingChip||dropLine<0||grabbed<0||grabbed>=int(chips.size()))return;
        const auto src=chips[grabbed];
        auto from=field(src.line),to=field(dropLine);
        auto piece=from.substr(src.start,src.length);
        std::vector<Chip> slots;
        for(auto c:chips)if(c.line==dropLine)slots.push_back(c);
        if(dropSlot<0||dropSlot>int(slots.size()))return;
        if(src.line==dropLine){
            // Reorder only placeholder values. Keep custom wording and separators at their original slots.
            std::vector<wstring> values;int old=0;
            for(auto c:slots){
                if(c.start==src.start)old=int(values.size());
                values.push_back(from.substr(c.start,c.length));
            }
            int dest=dropSlot-(dropSlot>old);
            if(dest==old)return;
            values.erase(values.begin()+old);values.insert(values.begin()+dest,piece);
            for(int i=int(slots.size())-1;i>=0;--i)from.replace(slots[i].start,slots[i].length,values[i]);
        }else{
            size_t lo=src.start,hi=lo+src.length;
            size_t left=lo,right=hi;
            while(right<from.size()&&from[right]==L' ')++right;
            while(left&&from[left-1]==L' ')--left;
            if(dividerAt(from,right)){
                hi=right+1;while(hi<from.size()&&from[hi]==L' ')++hi;
            }else if(left&&dividerAt(from,left-1)){
                lo=left-1;while(lo&&from[lo-1]==L' ')--lo;
            }else if(hi==from.size())lo=left;
            else hi=right;
            from.erase(lo,hi-lo);
            wstring sep=dividers[draft.separator];
            if(slots.empty()){
                if(!to.empty()&&to.back()!=L' ')to+=sep;
                to+=piece;
            }else if(dropSlot==int(slots.size())){
                to.insert(slots.back().start+slots.back().length,sep+piece);
            }else to.insert(slots[dropSlot].start,piece+sep);
            if(to.size()>128){message(L"Line limited to 128 characters");return;}
            field(dropLine)=to;
        }
        field(src.line)=from;dirty=true;until=0;focus(-1);
    }
    void fieldDraw(Canvas& c,int index,float y0){
        auto& value=field(index);bool focus=active==index;
        c.text(index?L"Second line":L"First line",49,y0-21,18,gray,true);
        if(focus)c.text(to_wstring(value.size())+L" / 128",635,y0-21,16,gray,false,144,2);
        c.box(49,y0,731,49,11,hover==20+index?0x9010101c:0x75090a13,
            focus?accent:0x36dcdce6,focus?1.8f:1.1f);
        zone(49,y0,673,49,20+index);zone(722,y0,58,49,22+index);
        c.box(733,y0+6,39,37,9,tint(hover==22+index?66:30));
        c.line(744,y0+24,760,y0+24,accent,2);c.line(752,y0+16,752,y0+32,accent,2);
        auto state=c.g.Save();c.g.SetClip(RectF(67,y0,648,49));
        DWORD lo=0,hi=0;
        if(focus&&edit)SendMessageW(edit,EM_GETSEL,(WPARAM)&lo,(LPARAM)&hi);
        if(focus){
            if(positions.empty()||measured!=value||measuredScale!=scale){
            measured=value;measuredScale=scale;
            positions.clear();
            for(size_t i=0;i<=value.size();++i){
                if(i<value.size()&&IS_LOW_SURROGATE(value[i]))continue;
                positions.emplace_back(c.measure(value.substr(0,i),22),int(i));
            }
            }
            float cursor=c.measure(value.substr(0,hi),22);
            offset=std::clamp(offset,std::max(0.f,cursor-642),cursor);
            if(hi>lo){
                auto start=c.measure(value.substr(0,lo),22);
                c.box(69+start-offset,y0+8,cursor-start,33,1,tint(95));
            }else if(blink)c.line(69+cursor-offset,y0+10,69+cursor-offset,y0+39,accent,1.7f);
        }
        float left=69-(focus?offset:0);
        for(size_t i=0;i<value.size();){
            size_t end=value.find(i<value.size()&&value[i]==L'{'?L'}':L'{',i);
            bool token=value[i]==L'{'&&end!=wstring::npos;
            if(end==wstring::npos)end=value.size();else if(token)++end;
            auto piece=value.substr(i,end-i);
            float span=c.measure(piece,22);
            if(token&&std::find(std::begin(tokens),std::end(tokens),piece)!=std::end(tokens)){
                bool held=movingChip&&grabbed==int(chips.size());
                chips.push_back({index,i,end-i,left,left+span});
                c.box(left-1,y0+7,span+2,35,7,tint(held?85:24));
            }
            c.text(piece,left,y0+24,22,token?accent:white,false,4096);
            left+=span;i=end;
        }
        if(movingChip&&dropLine==index){
            float marker=left;int slot=0;
            for(auto& chip:chips)if(chip.line==index){
                if(slot++==dropSlot){marker=chip.left;break;}
                marker=chip.right;
            }
            marker=std::clamp(marker,69.f,712.f);
            c.line(marker,y0+7,marker,y0+42,accent,3);
        }
        if(value.empty()&&!focus)c.text(index?L"Leave blank to hide":L"Playing Grand Theft Auto VI",69,y0+24,20,gray);
        c.g.Restore(state);
    }
    void siren(Canvas& c,float a,float b){
        Pen pen(accent,2);
        c.g.DrawArc(&pen,RectF(a-10,b-8,20,19),180,180);
        for(float side:{-1.f,1.f}){
            c.line(a+side*10,b+1,a+side*11,b+10,accent,2);
            c.line(a+side*11,b-11,a+side*15,b-15,accent,2);
            c.line(a+side*14,b-3,a+side*18,b-3,accent,2);
        }
        c.line(a,b-13,a,b-18,accent,2);
        c.box(a-15,b+10,30,5,2,0,accent,1.7f);
    }
    void draw(Canvas& c){
        hits.clear();chips.clear();accent=colour();
        if(ink(accent)==0xfffafaff)accent=0xff000000|((accent&0xfefefe)>>1)|0x808080;
        int alpha[]={182,220,248};
        c.box(1,1,828,748,23,(UINT(alpha[draft.opacity])<<24)|0x0e101b,0x52e8e2f4,1.2f);
        c.wash(2,2,826,746,22,tint(41),0x00080717,57);
        c.wash(49,21,47,47,14,accent,tint(155),55);
        float beat[]={9,19,30,15,8};
        for(int j=0;j<5;j++)c.box(58.f+j*6.3f,44.5f-beat[j]/2,4,beat[j],2,0xff191521);
        c.text(L"GTAVI Presence",110,43,29,white,true);
        c.box(341,29,58,29,9,tint(31));c.text(L"3.0.1",341,43,15,accent,true,58,1);
        const wchar_t* profiles[]={L"Shared",L"Jason",L"Lucia"};
        zone(418,22,138,45,80);
        c.box(418,26,138,36,12,tint(hover==80?60:26),tint(72));
        c.text(profiles[profile],428,43,18,accent,true,91,1);
        c.line(528,41,534,47,accent,2);c.line(534,47,540,41,accent,2);
        auto statusCol=online?mint:gray;
        c.box(574,26,149,36,18,online?0x1729eca0:0x14ffffff);
        c.box(590,39,10,10,5,statusCol);
        c.text(online?L"Connected":L"Offline",612,43,17,statusCol,true);
        zone(737,17,55,54,1);
        c.box(739,24,41,40,12,hover==1?0x29ffffff:0x10000000);
        c.line(752,37,766,51,white,2);c.line(752,51,766,37,white,2);
        const wchar_t* tabs[]={L"Appearance",L"Activities",L"Privacy",L"Settings",L"Presets"};
        float tx[]={54,220,372,505,642},tw[]={166,152,133,137,133};
        c.box(49,84,731,52,15,0x68050810,0x20ffffff);
        float t=transition?std::min(1.f,float(clockMs()-transition)/225.f):1.f;
        float leftOver=(1-t)*(1-t)*(1-t);
        c.box(tx[tab]+(tx[fromTab]-tx[tab])*leftOver,89,tw[tab]+(tw[fromTab]-tw[tab])*leftOver,42,11,tint(43),tint(67));
        if(t>=1)transition=0;
        for(int i=0;i<5;i++){
            zone(tx[i],84,tw[i],52,10+i);
            c.text(tabs[i],tx[i],109,20,tab==i?accent:hover==10+i?white:gray,tab==i,tw[i],1);
        }
        if(tab==1){
            c.text(L"ACTIVITY",49,163,16,gray,true);
            bool visible=draft.rows[id].enabled;
            zone(521,141,259,41,24);
            c.text(visible?L"Show on Discord":L"Generic status",521,162,17,hover==24?white:gray,false,196,2);
            c.box(730,150,49,25,12.5f,visible?accent:0x51ffffff);
            c.box(visible?757.f:733.f,153,19,19,9.5f,visible?0xff21192d:white);
            c.box(49,184,731,56,12,hover==19?0x2cffffff:0x15ffffff,popup==1?accent:0x32ffffff,1.2f);
            c.box(60,191,47,42,11,tint(30));
            zone(49,184,731,56,19);
            if(id==pursuit)siren(c,86,213);else c.symbol(0xe8d6,86,213,accent,25);
            c.text(names[id],121,212,21,white,true);
            c.line(742,209,750,217,white,2.3f);c.line(750,217,758,209,white,2.3f);
            fieldDraw(c,0,282);fieldDraw(c,1,367);
            if(!popup&&!chips.empty()&&active!=0)
                c.text(L"Drag fields to reorder",405,261,16,gray,false,371,2);
        }else{
            const wchar_t* captions[]={L"APPEARANCE",L"",L"SHARE ON DISCORD",L"PREFERENCES",L"DESIGN PRESETS"};
            c.text(captions[tab],49,165,16,gray,true);
            if(tab!=4)c.box(49,186,731,240,13,0x35040610,0x18ffffff);
            auto option=[&](int n,const wchar_t* title,const wchar_t* choice,bool enabled=false){
                float top=186+48.f*n;
                int code=30+n;
                zone(49,top,731,47,code);
                if(hover==code)c.box(49,top,731,47,7,0x19ffffff);
                if(n)c.line(68,top,761,top,0x13ffffff);
                c.text(title,68,top+23,20);
                if(choice){
                    c.text(choice,410,top+23,20,accent,false,321,2);
                    c.symbol(0xe76c,755,top+24,gray,14);
                }else{
                    c.box(715,top+10,51,27,13.5f,enabled?accent:0x51ffffff);
                    c.box(enabled?742.f:719.f,top+14,19,19,9.5f,enabled?0xff21192d:white);
                }
            };
            if(tab==0){
                for(int j=0;j<2;++j){
                    float col=510.f+137*j;
                    zone(col,145,132,36,60+j);
                    if(menuStyle==bool(j)||hover==60+j)c.box(col,145,132,36,9,tint(menuStyle==bool(j)?43:20));
                    c.text(j?L"Menu":L"Discord",col,162,18,menuStyle==bool(j)?accent:gray,true,132,1);
                }
                const wchar_t* art[]={L"Sunset VI",L"Classic",L"Hidden",L"Custom URL"};
                const wchar_t* stars[]={L"Filled ★★★",L"Outline ☆☆☆",L"Hidden"};
                const wchar_t* opacityLabels[]={L"Light",L"Smoked",L"Dark"};
                const wchar_t* size[]={L"Compact",L"Standard",L"Large"};
                if(menuStyle){
                    c.text(L"Accent colour",62,209,21);
                    for(int i=0;i<6;++i){
                        float col=432.f+i*56;
                        zone(col,186,50,46,70+i);
                        if(i==draft.accent||hover==70+i)c.box(col+5,189,40,40,20,0,i==draft.accent?white:gray,1.6f);
                        c.box(col+10,194,30,30,15,palette[i]);
                    }
                    zone(277,187,136,44,76);
                    c.box(278,191,135,36,10,tint(hover==76?59:23),tint(75));
                    c.box(289,201,16,16,8,colour(),white,1);
                    c.text(L"Custom",314,208,18,accent,true);
                    const wchar_t* sides[]={L"Right",L"Centre",L"Left"};
                    option(1,L"Open position",sides[draft.anchorSide]);
                    option(2,L"Animations",nullptr,draft.motion);
                    option(3,L"Panel opacity",opacityLabels[draft.opacity]);
                    option(4,L"Menu size",size[draft.zoom]);
                }else{
                option(0,L"Game logo",art[draft.art]);option(1,L"Wanted stars",stars[draft.style]);
                option(2,L"Show elapsed time",nullptr,draft.timer);
                const wchar_t* labels[]={L"Bar   |",L"Dot   ·",L"Bullet   •",L"Dash   —",L"Slash   /",L"Space"};
                option(3,L"New field separator",labels[draft.separator]);
                zone(49,378,580,48,77);
                c.text(L"Paste image URL",68,401,19,hover==77?white:accent,true);
                c.text(draft.image.empty()?L"Public HTTPS image":draft.image.substr(8,draft.image.find(L'/',8)-8),258,401,17,gray,false,350);
                if(!draft.image.empty()){zone(634,378,145,48,78);c.text(L"Remove",637,401,18,hover==78?white:accent,true,122,2);}
                }
            }else if(tab==2){
                option(0,L"Location",nullptr,draft.location);option(1,L"Vehicle model",nullptr,draft.vehicle);
                option(2,L"Character",nullptr,draft.character);option(3,L"Companion",nullptr,draft.companion);
                option(4,L"Mission titles and chapters",nullptr,draft.spoilers);
            }else{
                if(tab==4){
                    for(int i=0;i<3;i++){
                        float y0=190.f+61*i;
                        bool used=draft.used[i];
                        c.box(49,y0,731,53,9,0x1affffff);
                        c.text(L"Preset "+to_wstring(i+1),67,y0+26,21,white,true);
                        c.text(used?L"Saved design":L"Empty",196,y0+26,18,gray);
                        if(used){
                            zone(449,y0,120,53,50+i);
                            c.text(L"Load",449,y0+26,19,hover==50+i?white:accent,true,120,1);
                        }
                        zone(571,y0,207,53,53+i);
                        bool confirm=confirmSlot==i&&GetTickCount64()<confirmUntil;
                        c.text(confirm?L"Confirm overwrite":used?L"Overwrite":L"Save current",571,y0+26,19,hover==53+i?white:accent,true,207,1);
                    }
                    for(int j=0;j<2;++j){
                        float pos=49.f+372*j;
                        zone(pos,380,359,45,56+j);c.box(pos,380,359,45,11,tint(hover==56+j?52:23),tint(72));
                        c.text(j?L"Export current design":L"Import design",pos,401,19,accent,true,359,1);
                    }
                }else{
                wstring shortcutText=binding?L"Press keys · Esc to cancel":keyName(draft.shortcut);
                option(0,L"Open menu",shortcutText.c_str());option(1,L"Check for updates on launch",nullptr,draft.updatesOn);
                auto title=wstring(L"Show on Discord");
                option(2,title.c_str(),nullptr,draft.rows[id].enabled);
                if(profile&&personalised()){
                    zone(49,330,731,48,81);
                    c.text(wstring(profiles[profile])+L"  ·  Use shared design",68,353,19,hover==81?white:accent,true);
                }else c.text(L"Ctrl + P always opens the menu. Visibility applies per activity.",68,353,18,gray);
                using enum updates::State;
                auto st=updates::state.load();
                const wchar_t* msg=st==currentBuild?L"Up to date":st==offline?L"Check failed":st==checking?L"Checking...":
                    st==disabledByFile?L"Disabled by .no-update file":st==idle?L"Updates":L"Created by Reco";
                c.text(msg,62,408,18,accent,true);
                if(st==currentBuild||st==offline||st==idle){
                    zone(541,389,237,40,45);
                    c.text(L"Check for updates",541,408,18,hover==45?white:accent,false,223,2);
                }
                }
            }
        }
        c.text(L"DISCORD PREVIEW",49,454,16,gray,true);
        c.box(49,479,731,160,16,0xe81c1d25,0x30ffffff);
        c.wash(50,480,729,158,15,tint(22),0x0011111a,12);
        seenLive=liveVersion.load();
        bool useLive=previewLive&&online&&seenLive;
        for(int i=0;i<2;i++){
            float col=549.f+116*i;
            zone(col,435,115,37,47+i);
            bool chosen=useLive==bool(i);
            if(chosen||hover==47+i)c.box(col,437,115,33,10,chosen?tint(38):0x16ffffff);
            c.text(i?L"Live game":L"Example",col,453,17,chosen?accent:gray,chosen,115,1);
        }
        auto sample=useLive?currentView():example(id);
        Prefs viewPrefs=draft;
        if(useLive){viewPrefs=staged();selectCard(viewPrefs,sample.info.lead);}
        else if(profile&&id!=loading)sample.info.lead=profile==1?story::Lead::jason:story::Lead::lucia;
        auto preview=render(sample,viewPrefs);
        float left=77;
        if(viewPrefs.art!=2){
            c.box(68,497,124,124,15,0xf3131119);
            if(viewPrefs.art==3){
                c.symbol(0xe91b,130,543,accent,34);
                c.text(L"Custom URL",68,583,16,gray,true,124,1);
            }else{
            auto& pic=pics[viewPrefs.art];
            if(!pic.bmp)pic.load(module,104+viewPrefs.art);
            if(pic.bmp){
                if(viewPrefs.art==0)c.g.DrawImage(pic.bmp.get(),RectF(76,516,108,87));
                else c.g.DrawImage(pic.bmp.get(),RectF(72,501,116,116));
            }
            }
            left=214;
        }
        float start=511+(!viewPrefs.timer?15.f:0)+(preview.second.empty()?14.f:0);
        c.text(L"Grand Theft Auto VI",left,start,23,white,true);
        c.text(preview.first,left,start+34,21,white,false,751-left);
        if(!preview.second.empty())c.text(preview.second,left,start+65,21,gray,false,751-left);
        if(viewPrefs.timer){
            wstring elapsed=L"12:48";
            if(useLive&&sessionStart.load()){
                auto seconds=std::max(0LL,std::time(nullptr)-sessionStart.load());
                lastClock=GetTickCount64();
                wchar_t buf[48];swprintf_s(buf,L"%lld:%02lld",seconds/60,seconds%60);elapsed=buf;
            }
            c.symbol(0xe7fc,left+15,607,mint,25);c.text(elapsed,left+43,607,21,mint,true);}
        c.line(49,661,780,661,0x22ffffff);
        zone(48,675,137,60,2);
        c.symbol(0xe777,61,702,hover==2?white:gray,23);
        c.text(L"Reset",89,701,21,hover==2?white:gray);
        zone(589,678,191,48,3);
        c.wash(589,678,191,48,13,hover==3?white:accent,tint(204),18);
        c.text(L"Apply changes",589,702,19,0xff180d24,true,191,1);
        using enum updates::State;
        lastState=updates::state.load();
        if(GetTickCount64()<until)c.text(note,179,702,18,mint,false,394,1);
        else if(lastState==available||lastState==failed){
            zone(174,679,393,46,46);
            c.box(174,679,393,46,8,hover==46?tint(87):tint(40),tint(133));
            c.text((lastState==failed?L"Retry download  ·  ":L"Download update  ·  ")+updates::offeredTag,174,702,19,accent,true,393,1);
        }else if(lastState==downloading||lastState==ready)
            c.text(lastState==ready?L"Verified  ·  Installs on exit":L"Downloading and verifying...",179,702,18,mint,false,394,1);
        else if(dirty)c.text(L"Unsaved changes",179,702,17,gray,false,394,1);
        if(popup==4){
            zone(0,0,width,height,99);
            c.box(348,71,261,150,15,0xff191926,tint(118));
            for(int j=0;j<3;++j){
                float top=78.f+j*45;
                zone(355,top,246,44,82+j);
                if(profile==j||hover==82+j)c.box(355,top,246,44,9,tint(44));
                c.text(profiles[j],369,top+22,19,j==profile?accent:white,true);
                bool own=j&&(profile==j?personalised():draft.separate[j-1]);
                c.text(j?(own?L"Custom":L"Shared"):L"Default",464,top+22,16,gray,false,120,2);
            }
        }else if(popup){
            zone(0,0,width,height,99);
            std::array<int,10> options{};int total=0;
            if(popup==1)total=int(count);
            else for(int k=0;k<int(std::size(tokens));++k)if(offered(id,k,draft))options[total++]=k;
            int rows=(total+1)/2;
            float top=popup==1?243.f:popup==2?335.f:420.f;
            float popHeight=rows*40.f+(popup==1?16.f:79.f);
            c.box(44,top+4,741,popHeight+7,16,0x59000000);
            c.box(49,top,731,popHeight,14,0xff1b1c29,tint(119));
            if(popup>1){
                float bar=top+rows*40.f+16;
                c.line(66,bar,763,bar,0x44ffffff);
                c.text(L"Separators",73,bar+30,18,gray,true);
                const wchar_t* labels[]={L"|",L"·",L"•",L"—",L"/",L"Space"};
                for(int j=0;j<6;++j){
                    float col=219.f+j*92;
                    zone(col,bar+10,83,40,120+j);
                    c.box(col,bar+10,83,40,7,hover==120+j?tint(80):j==draft.separator?tint(56):0x18ffffff);
                    c.text(labels[j],col,bar+29,j==5?18.f:24.f,j==draft.separator?accent:white,true,83,1);
                }
            }
            for(int i=0;i<total;i++){
                int choice=popup==1?i:options[i];
                int code=100+choice;
                float a=57.f+i%2*358,b=top+8+i/2*40;
                zone(a,b,357,40,code);
                bool sel=popup==1&&i==id;
                if(hover==code||sel)c.box(a,b,357,40,6,hover==code?tint(64):tint(32));
                c.text(popup==1?names[i]:tokens[choice],a+15,b+20,19,sel||popup>1?accent:white,sel);
                if(sel)c.symbol(0xe73e,a+329,b+20,accent,16);
                if(popup==1&&!draft.rows[i].enabled)c.text(L"Hidden",a+211,b+20,16,gray,false,92,2);
            }
        }
    }
    // One premultiplied surface. The game owns this tool window, and the
    // compositor keeps its pixels separate from the game's render targets.
    // A move or uncover only needs the pixels already in the backing store.
    void present(){
        if(!open||!cached.bitmap||cached.widthPx!=w||cached.heightPx!=h)return;
        SIZE sz{w,h};POINT at{x,y},src{};BLENDFUNCTION alpha{AC_SRC_OVER,0,opacity,AC_SRC_ALPHA};
        UpdateLayeredWindow(wnd,nullptr,&at,&sz,cached.dc,&src,0,&alpha,ULW_ALPHA);
    }
    void paint(bool display=true){
        if(!open||!wnd||dragging||closing||!cached.resize(w,h))return;
        online=connected.load();
#ifdef PRESENCE_TEST
        ++renders;
#endif
        GdiFlush();
        int factor=scale<1.05f?2:1;
        if(factor==2)smooth.resize(size_t(w)*h*16);
        {
            Bitmap frame(w*factor,h*factor,w*factor*4,PixelFormat32bppPARGB,
                         factor==2?smooth.data():static_cast<BYTE*>(cached.pixels));
            Graphics g(&frame);g.Clear(Color(0,0,0,0));g.ScaleTransform(scale*factor,scale*factor);
            Canvas c(g);draw(c);g.Flush(FlushIntentionSync);
        }
        if(factor==2)resolve();
        if(display)present();
    }
    static float panelScale(int cw,int ch,int zoom){
        constexpr float ratios[]={.245f,.30f,.38f};
        return std::clamp(std::min(cw*ratios[zoom]/width,ch*.88f/height),.50f,1.45f);
    }
    void constrain(RECT& r)const{
        auto left=std::clamp(r.left,bounds.left,std::max(bounds.left,bounds.right-w));
        auto top=std::clamp(r.top,bounds.top,std::max(bounds.top,bounds.bottom-h));
        r={left,top,left+w,top+h};
    }
    void fit(bool reset){
        RECT rect{};GetClientRect(owner,&rect);
        POINT pt{};ClientToScreen(owner,&pt);
        bounds={pt.x,pt.y,pt.x+rect.right,pt.y+rect.bottom};
        scale=panelScale(rect.right,rect.bottom,draft.zoom);
        w=int(width*scale+.5f);h=int(height*scale+.5f);
        if(reset){x=pt.x+(draft.anchorSide==2?int(rect.right*.056f):draft.anchorSide==1?(rect.right-w)/2:int(rect.right*.944f)-w);y=pt.y+(rect.bottom-h)/2;}
        x=std::clamp(x,int(pt.x),int(pt.x+std::max(0L,rect.right-w)));
        y=std::clamp(y,int(pt.y),int(pt.y+std::max(0L,rect.bottom-h)));
        SetWindowPos(wnd,HWND_TOP,x,y,w,h,SWP_NOACTIVATE);
    }
    // Move only the composited surface. The game thread never waits for UI animation.
    void slide(bool out,ULONGLONG now){
        if(!out||!slideStart)restingY=y;
        closing=out;
        int distance=int(65*scale);
        int down=std::max(0,int(bounds.bottom-h-restingY));
        int up=std::max(0,int(restingY-bounds.top));
        displacement=down>=distance?distance:up>down?-std::min(distance,up):down;
        startY=out?y:restingY+displacement;
        fadeFrom=out?opacity:BYTE(12);
        slideStart=now;nextFrame=now;
    }
    void settle(){
        if(!slideStart||closing)return;
        slideStart=0;nextFrame=0;opacity=255;
        // Keep the cursor over the clicked control if input interrupts entry.
        present();
    }
    void advance(ULONGLONG now){
        if(!slideStart||now<nextFrame)return;
        nextFrame=now+8;
        float t=std::min(1.f,float(now-slideStart)/(closing?205.f:285.f));
        float u=closing?t*t:1.f-(1.f-t)*(1.f-t)*(1.f-t);
        int target=closing?restingY+displacement:restingY;
        y=int(std::lround(startY+(target-startY)*u));
        opacity=BYTE(std::lround(fadeFrom+((closing?0:255)-fadeFrom)*u));
        if(t>=1){slideStart=0;nextFrame=0;if(closing){finishHide(true);return;}}
        // Both position and opacity are submitted together from the same cached image.
        present();
    }
    void show(HWND game){
        if(!wnd)create(module);
        owner=game;confirmSlot=-1;transition=0;draft=snapshot();profile=0;dirty=false;note.clear();until=0;hover=active=press=-1;popup=0;
        SetWindowLongPtrW(wnd,GWLP_HWNDPARENT,(LONG_PTR)owner);
        fit(true);open=true;closing=false;slideStart=0;
        opacity=255;paint(false);
        if(draft.motion){slide(false,clockMs());advance(slideStart);}
        else present();
        ShowWindow(wnd,SW_SHOW);SetForegroundWindow(wnd);SetFocus(wnd);
        SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)));
        if(slideStart){slideStart=clockMs();nextFrame=slideStart+8;}
    }
    void hide(bool restore=true){
        if(restore&&draft.motion&&open&&!dragging){
            if(!closing)slide(true,clockMs());
            return;
        }
        finishHide(restore);
    }
    void finishHide(bool restore){
        slideStart=0;closing=false;
        open=dragging=selecting=false;
        if(wnd&&GetCapture()==wnd)ReleaseCapture();
        binding=false;ignoreKey=0;cancelChip();transition=0;popup=0;active=hover=press=-1;
        if(!wnd)return;
        auto host=owner;
        bool returnFocus=restore&&GetForegroundWindow()==wnd&&IsWindow(host);
        if(returnFocus)SetForegroundWindow(host);
        // A hidden layered window can still retain its compositor surface.
        // Dispose of both windows on their UI thread, including the child editor.
        SetWindowLongPtrW(wnd,GWLP_USERDATA,0);
        DestroyWindow(wnd);
        wnd=edit=owner=nullptr;
        GdiFlush();cached.reset();std::vector<BYTE>().swap(smooth);opacity=255;
        for(auto& pic:pics)pic.bmp.reset();
        if(returnFocus&&!GetForegroundWindow()&&IsWindow(host))SetForegroundWindow(host);
    }
    void focus(int i){
        if(active==i)return;
        active=i;offset=0;blink=true;
        if(i>=0){
            SetWindowTextW(edit,field(i).c_str());
            SendMessageW(edit,EM_SETSEL,field(i).size(),field(i).size());
        }
    }
    int cursorAt(float a){
        if(positions.empty())return 0;
        for(size_t i=1;i<positions.size();++i)
            if(a+offset-69<(positions[i-1].first+positions[i].first)/2)return positions[i-1].second;
        return positions.back().second;
    }
    void sync(){
        wchar_t buf[130]{};GetWindowTextW(edit,buf,129);
        wstring v=buf;
        if(!v.empty()&&IS_HIGH_SURROGATE(v.back()))v.pop_back();
        if(v!=field(active)){dirty=true;field(active)=v;until=0;}
        blink=true;nextBlink=GetTickCount64()+520;paint();
    }
    void message(const wchar_t* msg){note=msg;until=GetTickCount64()+2500;}
    void insertChoice(int k){
        focus(popup-2);
        DWORD start=0,end=0;
        SendMessageW(edit,EM_GETSEL,(WPARAM)&start,(LPARAM)&end);
        const auto& text=field(active);
        if(start>end||end>text.size())return;
        bool divider=k>=20;
        wstring value;
        if(divider){
            if(k>=26)return;
            draft.separator=k-20;dirty=true;
            while(start&&text[start-1]==L' ')--start;
            while(end<text.size()&&text[end]==L' ')++end;
            if(start&&wcschr(L"|·•—/",text[start-1])){
                --start;while(start&&text[start-1]==L' ')--start;
            }
            value=dividers[draft.separator];
        }else{
            if(k<0||k>=int(std::size(tokens)))return;
            value=tokens[k];
            // Separate neighbouring placeholders, preserving hand-written phrases.
            if(start&&text[start-1]==L'}')value=dividers[draft.separator]+value;
            if(end<text.size()&&text[end]==L'{')value+=dividers[draft.separator];
        }
        if(text.size()-(end-start)+value.size()>128){message(L"Line limited to 128 characters");return;}
        SendMessageW(edit,EM_SETSEL,start,end);
        SendMessageW(edit,EM_REPLACESEL,TRUE,(LPARAM)value.c_str());sync();
    }
    void act(int code){
        if(tab==3&&code==30){binding=!binding;until=0;return;}
        binding=false;
        if(code<53||code>55)confirmSlot=-1;
        if(code==80){focus(-1);popup=4;return;}
        if(code>=82&&code<=84&&popup==4){changeProfile(code-82);return;}
        if(code==81&&profile&&tab==3){useShared();return;}
        if(tab==4&&(code==56||code==57)){transfer(code==57);return;}
        if(tab==0&&code==76&&menuStyle){chooseAccent();return;}
        if(tab==0&&code==77&&!menuStyle){
            message(pasteArt()?L"Image linked · Apply to use":L"Copy a public HTTPS image link first");return;
        }
        if(tab==0&&code==78&&!menuStyle){
            draft.image.clear();if(draft.art==3)draft.art=0;dirty=true;until=0;return;
        }
        if(code==47){previewLive=false;return;}
        if(code==48){
            if(!previewLive&&(!online||!liveVersion.load())){message(L"Waiting for a live Discord session");return;}
            previewLive=true;return;
        }
        if(tab==4&&code>=50&&code<=55){
            int i=(code-50)%3;
            if(code<53){
                if(!draft.used[i])return;
                loadLook(draft.slots[i]);message(L"Loaded preset · Apply to keep");
            }else{
                if(draft.used[i]&&(confirmSlot!=i||GetTickCount64()>=confirmUntil)){
                    confirmSlot=i;confirmUntil=GetTickCount64()+3000;return;
                }
                confirmSlot=-1;draft.slots[i]=draft;draft.used[i]=true;message(L"Preset staged · Apply to keep");
            }
            dirty=true;return;
        }
        if(tab==0&&(code==60||code==61)){menuStyle=code==61;return;}
        if(tab==0&&menuStyle&&code>=70&&code<=75){draft.accent=code-70;dirty=true;until=0;return;}
        if(code==1){hide();return;}
        if(code==45){updates::start(module);return;}
        if(code==46){updates::start(module,true);return;}
        if(code==99){popup=0;return;}
        if(code>=100){
            int k=code-100;
            if(popup==1&&k<int(count)){id=k;focus(-1);previewLive=false;}
            else if(popup>=2){insertChoice(k);}
            popup=0;return;
        }
        if(code==22||code==23){focus(code-22);popup=code-20;return;}
        focus(-1);popup=0;
        if(code>=10&&code<=14){fromTab=tab;tab=code-10;transition=draft.motion?clockMs():0;nextFrame=0;return;}
        if((code==24&&tab==1)||(code==32&&tab==3)){
            draft.rows[id].enabled=!draft.rows[id].enabled;
            dirty=true;previewLive=false;until=0;return;
        }
        if(code==19){popup=1;return;}
        if(code==3){
            if(persist(staged())){dirty=false;message(L"Changes saved");fit(false);}
            else message(L"Could not save settings");
            return;
        }
        if(code==2){
            if(tab==4){draft.slots=snapshot().slots;draft.used=snapshot().used;message(L"Preset changes reverted");return;}
            Prefs defaults;
            if(tab==1)draft.rows[id]=defaults.rows[id];
            if(tab==0){
                if(menuStyle){draft.accent=draft.anchorSide=0;draft.motion=true;draft.opacity=draft.zoom=1;fit(true);}
                else {draft.image.clear();draft.separator=1;draft.style=draft.art=0;draft.timer=true;}
            }
            if(tab==2)draft.location=draft.vehicle=draft.character=draft.companion=draft.spoilers=true;
            if(tab==3){draft.shortcut=0;draft.updatesOn=true;}
            dirty=true;until=0;return;
        }
        if(code<30||code>34)return;
        dirty=true;until=0;
        auto cycle=[](int& n){n=(n+1)%3;};
        if(tab==0){
            if(menuStyle){
                if(code==31){cycle(draft.anchorSide);fit(true);}
                if(code==32){draft.motion=!draft.motion;transition=0;}
                if(code==33)cycle(draft.opacity);
                if(code==34){cycle(draft.zoom);fit(true);}
                return;
            }
            if(code==30)draft.art=(draft.art+1)%(draft.image.empty()?3:4);
            if(code==31)cycle(draft.style);
            if(code==32)draft.timer=!draft.timer;
            if(code==33)draft.separator=(draft.separator+1)%6;
        }else if(tab==2){
            bool* flags[]={&draft.location,&draft.vehicle,&draft.character,&draft.companion,&draft.spoilers};
            auto& b=*flags[code-30];b=!b;
        }else if(tab==3){

            if(code==31)draft.updatesOn=!draft.updatesOn;

        }
    }
    LRESULT event(UINT msg,WPARAM key,LPARAM data){
        float a=GET_X_LPARAM(data)/scale,b=GET_Y_LPARAM(data)/scale;
        switch(msg){
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{
            PAINTSTRUCT ps{};BeginPaint(wnd,&ps);
            EndPaint(wnd,&ps);return 0;
        }
        // Let the desktop compositor drag the window at desktop refresh speed.
        // Do not recompute layout, resize or bring to front on mouse movement.
        case WM_NCHITTEST:{
            POINT pt{GET_X_LPARAM(data),GET_Y_LPARAM(data)};
            ScreenToClient(wnd,&pt);
            if(!popup&&pt.y>=0&&pt.y<76*scale&&pt.x>=0&&pt.x<737*scale&&!(pt.x>=418*scale&&pt.x<556*scale))return HTCAPTION;
            return HTCLIENT;
        }
        case WM_NCLBUTTONDBLCLK:return 0;
        case WM_ENTERSIZEMOVE:settle();dragging=true;return 0;
        case WM_MOVING:constrain(*reinterpret_cast<RECT*>(data));return TRUE;
        case WM_MOVE:x=GET_X_LPARAM(data);y=GET_Y_LPARAM(data);return 0;
        case WM_EXITSIZEMOVE:dragging=false;hover=-1;paint();return 0;
        case WM_CLOSE:hide();return 0;
        case WM_SETCURSOR:
            SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW((hover==20||hover==21)?32513:hover>=0?32649:32512)));return TRUE;
        case WM_MOUSEMOVE:{
            if(dragging||slideStart)return 0;
            if(grabbed>=0){
                aimChip(a,b);
                SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(movingChip?32646:32649)));
                return 0;
            }
            if(chipAt(a,b)>=0)SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32649)));
            if(selecting&&active>=0){SendMessageW(edit,EM_SETSEL,anchor,cursorAt(a));paint();return 0;}
            int code=hit(a,b);
            if(code!=hover){hover=code;paint();}
            return 0;
        }
        case WM_LBUTTONDOWN:{
            if(closing)return 0;
            settle();
            SetFocus(wnd);press=hit(a,b);SetCapture(wnd);
            grabbed=chipAt(a,b);downX=a;downY=b;
            if(grabbed>=0)return 0;
            if(press==20||press==21){
                focus(press-20);paint();anchor=cursorAt(a);selecting=true;
                SendMessageW(edit,EM_SETSEL,anchor,anchor);paint();
            }
            return 0;
        }
        case WM_CAPTURECHANGED:{
            bool redraw=movingChip;cancelChip();selecting=false;press=-1;
            if(redraw)paint();
            return 0;
        }
        case WM_LBUTTONUP:{
            if(grabbed>=0){
                aimChip(a,b);
                if(movingChip)moveChip();
                else if(press==20||press==21){
                    focus(press-20);paint();int at=cursorAt(a);SendMessageW(edit,EM_SETSEL,at,at);
                }
                cancelChip();ReleaseCapture();press=-1;paint();return 0;
            }
            int k=hit(a,b);
            bool fire=press==k&&!dragging&&!selecting;
            ReleaseCapture();selecting=dragging=false;press=-1;
            if(fire)act(k);
            paint();return 0;
        }
        case WM_SYSKEYDOWN:
        case WM_KEYDOWN:
            if(binding){
                if(key==VK_ESCAPE){binding=false;paint();return 0;}
                if(key==VK_CONTROL||key==VK_SHIFT||key==VK_MENU)return 0;
                if(data&(1LL<<30))return 0;
                int code=int(key)|mods();
                if(!allowedKey(code)){message(L"Choose a letter, number or function key");paint();return 0;}
                draft.shortcut=code;binding=false;ignoreKey=int(key);dirty=true;
                message(L"Press Apply changes to save");paint();return 0;
            }
            if(msg==WM_SYSKEYDOWN)break;
            if(grabbed>=0){
                if(key==VK_ESCAPE){cancelChip();ReleaseCapture();paint();}
                return 0;
            }
            if(key==VK_ESCAPE){
                if(popup){popup=0;paint();}
                else hide();
                return 0;
            }
            if(key==VK_F12)return 0;
            if(key==VK_RETURN){if(!popup)act(3);paint();return 0;}
            if(key==VK_TAB&&tab==1){popup=0;focus(active==0?1:0);paint();return 0;}
            if(active>=0&&!popup){
                if((GetKeyState(VK_CONTROL)&0x8000)&&key=='A')SendMessageW(edit,EM_SETSEL,0,-1);
                else if(key==VK_LEFT||key==VK_RIGHT||key==VK_HOME||key==VK_END||key==VK_DELETE)
                    SendMessageW(edit,msg,key,data);
                sync();
            }
            return 0;
        case WM_CHAR:
            if(grabbed<0&&active>=0&&!popup&&(key>=32||key==8||key==3||key==22||key==24||key==26)){
                SendMessageW(edit,msg,key,data);sync();
            }
            return 0;
        }
        return DefWindowProcW(wnd,msg,key,data);
    }
    static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM key,LPARAM data){
        auto self=(Menu*)GetWindowLongPtrW(hwnd,GWLP_USERDATA);
        if(!self)return DefWindowProcW(hwnd,msg,key,data);
        try{return self->event(msg,key,data);}catch(...){self->hide();return 0;}
    }
    void create(HMODULE m){
        init(m);
        WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=m;wc.lpszClassName=L"GTAVIPresencePanel30";
        wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
        if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)throw std::runtime_error("Window class");
        wnd=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_LAYERED,wc.lpszClassName,L"GTAVI Presence",WS_POPUP,0,0,width,height,nullptr,nullptr,m,nullptr);
        if(!wnd)throw std::runtime_error("Window");
        SetWindowLongPtrW(wnd,GWLP_USERDATA,(LONG_PTR)this);
        edit=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|ES_AUTOHSCROLL,0,0,800,30,wnd,nullptr,m,nullptr);
        if(!edit){finishHide(false);throw std::runtime_error("Edit");}
        SendMessageW(edit,EM_SETLIMITTEXT,128,0);
    }
    void loop(HMODULE m){
        init(m);
        bool held=false;
        auto shortcut=snapshot().shortcut;
        auto lastRevision=revision.load();
        while(true){
            MsgWaitForMultipleObjectsEx(0,nullptr,open?(slideStart||transition?8:20):25,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            MSG msg{};
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT){finishHide(false);return;}
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            auto fg=GetForegroundWindow();DWORD pid{};
            if(fg)GetWindowThreadProcessId(fg,&pid);
            if(!fg||pid!=GetCurrentProcessId()){
                if(open)hide(false);
                held=false;continue;
            }
            auto down=[](int vk){return (GetAsyncKeyState(vk)&0x8000)!=0;};
            if(ignoreKey&&!down(ignoreKey))ignoreKey=0;
            if(lastRevision!=revision.load()){lastRevision=revision.load();shortcut=snapshot().shortcut;}
            bool pressed=!binding&&!ignoreKey&&pressedKey(shortcut,down,open&&active>=0);
            if(pressed&&!held){
                if(open)hide();
                else if(fg!=wnd&&!IsIconic(fg)){
                    RECT r{};GetClientRect(fg,&r);
                    if(r.right>=640&&r.bottom>=400)show(fg);
                }
            }
            held=pressed;
            if(!open)continue;
            if(fg==owner&&!pressed&&GetForegroundWindow()!=wnd){hide(false);continue;}
            auto now=GetTickCount64();bool refresh=false;
            auto frameNow=clockMs();
            advance(frameNow);if(!open||closing||slideStart)continue;
            if(previewLive&&online&&draft.timer&&seenLive&&sessionStart.load()&&now-lastClock>=1000)refresh=true;
            if(active>=0&&!popup&&now>=nextBlink){nextBlink=now+520;blink=!blink;refresh=true;}
            if(until&&now>=until){until=0;refresh=true;}
            if(confirmSlot>=0&&now>=confirmUntil){confirmSlot=-1;refresh=true;}
            if(transition&&frameNow>=nextFrame){nextFrame=frameNow+12;refresh=true;}
            if(previewLive&&seenLive!=liveVersion.load())refresh=true;
            if(refresh||online!=connected.load()||lastState!=updates::state.load())paint();
        }
    }
};
inline DWORD WINAPI run(void* arg) noexcept{
    try{
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        winrt::init_apartment();
        GdiplusStartupInput input;ULONG_PTR token{};
        if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
        Menu menu;menu.loop(static_cast<HMODULE>(arg));
    }catch(...){presence::report("Menu thread stopped.");}
    return 0;
}
}

