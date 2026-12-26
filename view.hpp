#pragma once
#include "layout.hpp"
#include "project.hpp"
#include "imgui.h"
namespace ui {
using namespace ImGui;
using namespace lens;
const ImVec4 mint{.32f,.9f,.77f,1}, muted{.55f,.63f,.74f,1}, amber{1,.66f,.38f,1};
ImFont *mono,*title;
void theme(){
    auto& io=GetIO();
    io.IniFilename=nullptr;
    auto font=[&](const char* file,float size){
        auto f=io.Fonts->AddFontFromFileTTF(file,size);
        return f?f:io.Fonts->AddFontDefault();
    };
    font("C:/Windows/Fonts/segoeui.ttf",18);
    mono=font("C:/Windows/Fonts/consola.ttf",17);
    title=font("C:/Windows/Fonts/seguisb.ttf",26);
    auto& s=GetStyle();
    s.WindowPadding={20,18}; s.ItemSpacing={10,10}; s.FramePadding={10,7};
    s.FrameBorderSize=1; s.FrameRounding=6; s.ChildRounding=10; s.CellPadding={8,5};
    auto c=s.Colors;
    c[ImGuiCol_WindowBg]={.045f,.06f,.095f,1};
    c[ImGuiCol_ChildBg]={.075f,.098f,.145f,1};
    c[ImGuiCol_FrameBg]={.085f,.12f,.18f,1};
    c[ImGuiCol_TableHeaderBg]={.13f,.19f,.26f,1};
    c[ImGuiCol_Button]={.14f,.22f,.31f,1};
    c[ImGuiCol_ButtonHovered]=c[ImGuiCol_HeaderHovered]={.12f,.4f,.42f,1};
    c[ImGuiCol_CheckMark]=mint;
    c[ImGuiCol_Border]={.17f,.22f,.3f,1};
}
ImU32 color(int id){
    static ImU32 palette[]={0xffc7e75a,0xfffcaf78,0xfff49eba,0xff92d4fd,0xffb5a3ff,0xff9ae39c,0xffebcc67};
    return id<0?0xff354a76:palette[id%7];
}
void mapView(const Layout& l,int active,int base){
    TextColored(muted,"BYTE MAP    /    16 bytes per row");
    SameLine(); TextColored(amber,"// padding");
    float step=(GetContentRegionAvail().x-84)/16;
    ImGuiListClipper rows;
    rows.Begin((l.size+15)/16,36);
    while(rows.Step())for(int r=rows.DisplayStart;r<rows.DisplayEnd;r++){
        auto p=GetCursorScreenPos();
        auto d=GetWindowDrawList();
        char label[32]; snprintf(label,sizeof label,"%08X",16*r);
        d->AddText({p.x,p.y+5},GetColorU32(r%4?muted:mint),label);
        if((base+r*16)%64==0)d->AddLine({p.x,p.y-3},{p.x+84+16*step,p.y-3},GetColorU32(mint));
        for(int j=0;j<16&&16*r+j<l.size;j++){
            int b=r*16+j;
            if(b%16&&(base+b)%64==0)d->AddLine({p.x+82+j*step,p.y},{p.x+82+j*step,p.y+28},GetColorU32(mint),2);
            const Field* hit=nullptr;
            for(auto& f:l.fields)if((!l.overlay||active==f.id)&&b>=f.offset&&b<f.offset+f.bytes){hit=&f;break;}
            ImVec2 a{p.x+84+j*step,p.y},z{a.x+step-3,a.y+28};
            d->AddRectFilled(a,z,color(hit&&hit->bits<0?hit->id:-1),4);
            snprintf(label,sizeof label,"%02X",b%256);
            if(hit&&hit->bits>0){
                for(auto& f:l.fields){
                    if(f.offset!=hit->offset||f.bits<=0||(l.overlay&&f.id!=active))continue;
                    int first=f.bit-8*(b-f.offset);
                    int left=max(0,first),right=min(8,first+f.bits);
                    float dx=(z.x-a.x)/8;
                    if(left<right)d->AddRectFilled({a.x+dx*left,a.y},{a.x+dx*right-0.5f,z.y},color(f.id));
                }
            }
            else if(step>24)d->AddText({a.x+(step-21)/2,a.y+5},hit?0xff241609:0xffcedaff,hit?label:"//");
            if(IsMouseHoveringRect(a,z)){
                if(hit&&hit->bits>0){
                    int bit=clamp(int(8*(GetIO().MousePos.x-a.x)/(z.x-a.x)),0,7);
                    int local=bit+8*(b-hit->offset);
                    const char* label="unused";
                    for(auto& f:l.fields)if((!l.overlay||active==f.id)&&f.offset==hit->offset&&f.bit<=local&&local<f.bit+f.bits)label=f.name.c_str();
                    SetTooltip("+%d   bit %d   %s",base+b,bit,label);
                }else SetTooltip("+%d   %s   |   line %d",base+b,hit?hit->name.c_str():"padding",(base+b)/64);
            }
        }
        Dummy({1,26});
    }
}
struct Level {int field,index;};
inline vector<Level> path;
inline int active{};
void resetView(){path.clear();active=0;}
void inspect(Layout root,int pack,bool compact){
    int original=root.size;
    root.arrange(compact);
    int base=0;
    const Layout* node=&root;
    string trail=root.name;
    if(!path.empty()){
        if(Button("< Back")){path.pop_back();active=0;}
        SameLine();
    }
    for(auto& level:path){
        auto& f=node->fields.at(level.field);
        trail+="."+f.name;
        if(f.count>1)trail+="["+to_string(level.index)+"]";
        base+=f.offset+level.index*f.child->size;
        node=f.child.get();
    }
    const auto& l=*node;
    TextColored(mint,"%s  /  %s  +%d",l.overlay?"UNION":"STRUCT",trail.c_str(),base);
    if(IsItemHovered())SetTooltip("%s",trail.c_str());
    if(!path.empty()){
        const Layout* parent=&root;
        for(size_t i=0;i+1<path.size();++i)parent=parent->fields[path[i].field].child.get();
        int count=parent->fields[path.back().field].count;
        if(count>1){
            SetNextItemWidth(200);
            SliderInt("Array index",&path.back().index,0,count-1,"%d",ImGuiSliderFlags_AlwaysClamp);
        }
    }
    PushFont(title); TextColored(mint,"%d B",l.size); PopFont();
    SameLine(); Text("   align %d   /   %d B local padding",l.alignment,l.padding);
    if(root.simple){SameLine();Text("  /   %d B saved",original-root.size);}
    if(l.overlay&&!l.fields.empty()){
        active=clamp(active,0,int(l.fields.size())-1);
        SetNextItemWidth(220);
        if(BeginCombo("Union member",l.fields[active].name.c_str())){
            for(auto& f:l.fields)if(Selectable(f.name.c_str(),active==f.id))active=f.id;
            EndCombo();
        }
    }
    PushFont(mono);
    BeginChild("map",{0,min(188.f,44.f+36*((l.size+15)/16))});
    mapView(l,active,base);
    EndChild();
    PopFont();
    int enter=-1;
    if(BeginTable("fields",6,ImGuiTableFlags_RowBg|ImGuiTableFlags_Resizable)){
        TableSetupColumn("Member",ImGuiTableColumnFlags_WidthStretch,1.6f);
        TableSetupColumn("Type",ImGuiTableColumnFlags_WidthStretch,1.7f);
        for(auto h:{"Offset","Bytes","Align","Bits"})TableSetupColumn(h,ImGuiTableColumnFlags_WidthStretch,1);
        TableHeadersRow();
        for(size_t i=0;i<l.fields.size();++i){
            auto& f=l.fields[i];
            TableNextColumn();
            PushStyleColor(ImGuiCol_Text,color(f.id));
            if(f.child){
                if(Selectable(("> "+f.name).c_str()))enter=int(i);
            }else TextUnformatted(f.name.c_str());
            PopStyleColor();
            if(IsItemHovered())SetTooltip("%s   absolute +%d",f.name.c_str(),base+f.offset);
            TableNextColumn(); Text("%s%s",f.type.c_str(),f.suffix.c_str());
            if(IsItemHovered())SetTooltip("%s%s",f.type.c_str(),f.suffix.c_str());
            TableNextColumn(); Text("%d",f.offset);
            TableNextColumn(); Text("%d",f.bytes);
            TableNextColumn(); Text("%d",f.alignment);
            TableNextColumn();
            if(f.bits>0)Text("%d-%d",f.bit,f.bit+f.bits-1);
            else TextUnformatted(f.bits==0?"break":"-");
        }
        EndTable();
    }
    if(enter>=0){path.push_back({enter,0});active=0;SetScrollY(0);}
    if(!path.empty())return;
    if(Button("Copy C++ layout")){
        ostringstream s;
        s<<"#include <cstdint>\n#include <cstddef>\n#include <stdint.h>\n#include <stddef.h>\n#pragma pack(push, "<<pack<<")\n";
        if(!l.simple)s<<l.source<<"\n";
        else {
        s<<"struct "<<l.name<<" {\n";
        for(auto& f:l.fields)s<<"    "<<f.type<<" "<<f.name<<f.suffix<<"; // +"<<f.offset<<"\n";
        s<<"};\n";
        }
        s<<"#pragma pack(pop)\nstatic_assert(sizeof("<<l.name<<") == "<<l.size<<");\n";
        SetClipboardText(s.str().c_str());
    }
    if(compact)TextColored(amber,"Preview changes member order and may break ABI.");
}
inline bool dirty=false;
inline bool discard(HWND owner){
    return !dirty||MessageBoxW(owner,L"Discard unsaved changes?",L"StructLens",MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)==IDYES;
}
void draw(HWND owner){
    static char source[doc::capacity]=R"(struct Header {
    uint16_t kind : 4;
    uint16_t flags : 5;
    uint16_t length : 7;
};

union Payload {
    float value;
    uint32_t raw;
    char bytes[4];
};

struct Packet {
    Header headers[2];
    Payload data;
    uint8_t mode : 3;
    uint8_t state : 5;
    void* owner;
};)";
    static int arch=1,packing=3;
    static bool compact=false;
    static Layout l;
    SetNextWindowPos({0,0});SetNextWindowSize(GetIO().DisplaySize);
    Begin("Workspace",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove);
    PushFont(title);TextColored(mint,"StructLens");PopFont();
    SameLine();TextColored(muted,"  /   MSVC");
    SameLine(); SetNextItemWidth(94);dirty|=Combo("##arch",&arch,"x86\0x64\0");
    SameLine();TextUnformatted("Pack");SameLine();SetNextItemWidth(76);dirty|=Combo("##pack",&packing,"1\0""2\0""4\0""8\0");
    SameLine();BeginDisabled(!l.simple);dirty|=Checkbox("Reorder preview",&compact);EndDisabled();
    if(!l.simple){SameLine();TextColored(muted,"Fixed member order");}
    float w=max(920.f,GetContentRegionAvail().x);
    BeginChild("editor",{w*.36f,0},ImGuiChildFlags_Borders);
    static doc::Path current;
    constexpr auto filter=L"StructLens projects\0*.slens\0";
    bool ctrl=GetIO().KeyCtrl;
    static string notice;
    bool loaded=false;
    if(Button("Import header")){
        try{
            auto path=doc::choose(owner,L"C++ headers\0*.h;*.hpp;*.hh;*.hxx\0All files\0*.*\0");
            if(!path.empty()){
                auto data=doc::header(doc::readText(path));
                if(discard(owner)){
                    current.clear();
                    strcpy_s(source,data.c_str());loaded=dirty=true;compact=false;
                    notice="Header imported";
                }
            }
        }catch(const exception& e){notice=e.what();}
    }
    SameLine();
    if(Button("Open")||(ctrl&&IsKeyPressed(ImGuiKey_O,false))){
        try{
            auto file=doc::choose(owner,filter);
            if(!file.empty()){
                auto p=doc::load(file);
                if(discard(owner)){
                    current=file;
                    strcpy_s(source,p.source.c_str());
                    arch=p.arch;packing=p.packing;compact=p.compact;
                    loaded=true;dirty=false;notice="Project opened";
                }
            }
        }catch(const exception& e){notice=e.what();}
    }
    SameLine();
    bool saveNow=Button("Save")||(ctrl&&IsKeyPressed(ImGuiKey_S,false));
    SameLine();
    bool saveAs=Button("As...")||(saveNow&&GetIO().KeyShift);
    if(IsItemHovered())SetTooltip("Save as   Ctrl+Shift+S");
    if(saveNow||saveAs){
        try{
            auto file=(saveAs||current.empty())?doc::choose(owner,filter,true):current;
            if(!file.empty()){
                doc::save(file,{source,arch,packing,compact});
                current=file;dirty=false;notice="Project saved";
            }
        }catch(const exception& e){notice=e.what();}
    }
    PushFont(mono);
    bool changed=InputTextMultiline("##code",source,sizeof source,{-1,-76},ImGuiInputTextFlags_AllowTabInput);
    PopFont();
    dirty|=changed;
    static wstring lastTitle;
    wstring caption=wstring(dirty?L"* ":L"")+(current.empty()?L"Untitled":current.filename().wstring())+L" - StructLens 1.0.0";
    if(lastTitle!=caption){SetWindowTextW(owner,caption.c_str());lastTitle=caption;}
    if(changed)notice="Unsaved edits";
    TextColored(muted,"%s",notice.empty()?"Click > to inspect a nested record":notice.c_str());
    if(IsItemHovered()&&!notice.empty())SetTooltip("%s",notice.c_str());
    TextColored(mint,"64 B lines   /   bits run low to high");
    EndChild(); SameLine();
    BeginChild("layout",{w*.64f-10,0},ImGuiChildFlags_Borders);
    static string error;
    static int last=-1;
    if(loaded||changed||last!=arch*10+packing){
        resetView();
        last=arch*10+packing;
        try{l=parse(source,arch?8:4,1<<packing);error.clear();}
        catch(const exception& e){error=e.what();}
    }
    if(error.empty())inspect(l,1<<packing,compact&&l.simple);
    else TextColored(amber,"%s",error.c_str());
    EndChild();End();
}
}
