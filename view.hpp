#pragma once
#include "layout.hpp"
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
    s.FrameRounding=6; s.ChildRounding=10; s.CellPadding={8,5};
    auto c=s.Colors;
    c[ImGuiCol_WindowBg]={.045f,.06f,.095f,1};
    c[ImGuiCol_ChildBg]={.075f,.098f,.145f,1};
    c[ImGuiCol_FrameBg]={.045f,.065f,.105f,1};
    c[ImGuiCol_Button]={.14f,.22f,.31f,1};
    c[ImGuiCol_ButtonHovered]=c[ImGuiCol_HeaderHovered]={.12f,.4f,.42f,1};
    c[ImGuiCol_CheckMark]=mint;
    c[ImGuiCol_Border]={.17f,.22f,.3f,1};
}
ImU32 color(int id){
    static ImU32 palette[]={0xffc7e75a,0xfffcaf78,0xfff49eba,0xff92d4fd,0xffb5a3ff,0xff9ae39c,0xffebcc67};
    return id<0?0xff354a76:palette[id%7];
}
void mapView(const Layout& l){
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
        if(r%4==0)d->AddLine({p.x,p.y-3},{p.x+84+16*step,p.y-3},GetColorU32(mint));
        for(int j=0;j<16&&16*r+j<l.size;j++){
            int b=r*16+j;
            const Field* hit=nullptr;
            for(auto& f:l.fields)if(b>=f.offset&&b<f.offset+f.bytes){hit=&f;break;}
            ImVec2 a{p.x+84+j*step,p.y},z{a.x+step-3,a.y+28};
            d->AddRectFilled(a,z,color(hit?hit->id:-1),4);
            snprintf(label,sizeof label,"%02X",b%256);
            if(step>24)d->AddText({a.x+(step-21)/2,a.y+5},hit?0xff241609:0xffcedaff,hit?label:"//");
            if(IsMouseHoveringRect(a,z))SetTooltip("+%d   %s   |   line %d",b,hit?hit->name.c_str():"padding",b/64);
        }
        Dummy({1,26});
    }
}
void inspect(Layout l,int pack,bool compact){
    int original=l.size;
    l.arrange(compact);
    PushFont(title); TextColored(mint,"%d B",l.size); PopFont();
    SameLine(); Text("   align %d    /    %d B padding    /    %d B saved",l.alignment,l.padding,original-l.size);
    PushFont(mono);
    mapView(l);
    PopFont();
    Spacing();
    if(BeginTable("fields",5,ImGuiTableFlags_RowBg)){
        for(auto h:{"Member","Type","Offset","Bytes","Align"})TableSetupColumn(h);
        TableHeadersRow();
        for(auto& f:l.fields){
            TableNextColumn(); TextColored(ColorConvertU32ToFloat4(color(f.id)),"%s",f.name.c_str());
            TableNextColumn(); Text("%s%s",f.type.c_str(),f.suffix.c_str());
            TableNextColumn(); Text("%d",f.offset);
            TableNextColumn(); Text("%d",f.bytes);
            TableNextColumn(); Text("%d",f.alignment);
        }
        EndTable();
    }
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
void draw(){
    static char source[16384]="struct Particle {\n    uint8_t flags;\n    void* owner;\n    float position[3];\n    bool active;\n    double time;\n    uint16_t layer;\n};";
    static int arch=1,packing=3;
    static bool compact=false;
    SetNextWindowPos({0,0});SetNextWindowSize(GetIO().DisplaySize);
    Begin("Workspace",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove);
    PushFont(title);TextColored(mint,"StructLens");PopFont();
    SameLine();TextColored(muted,"  /   MSVC");
    SameLine(); SetNextItemWidth(94);Combo("##arch",&arch,"x86\0x64\0");
    SameLine();TextUnformatted("Pack");SameLine();SetNextItemWidth(76);Combo("##pack",&packing,"1\0""2\0""4\0""8\0");
    SameLine();Checkbox("Reorder preview",&compact);
    float w=max(920.f,GetContentRegionAvail().x);
    BeginChild("editor",{w*.36f,0},ImGuiChildFlags_Borders);
    TextColored(muted,"SOURCE    /    C++");
    PushFont(mono);
    bool changed=InputTextMultiline("##code",source,sizeof source,{-1,-76},ImGuiInputTextFlags_AllowTabInput);
    PopFont();
    TextColored(muted,"One declaration per field   /   // comments");
    TextColored(mint,"64 B cache lines   /   aligned base");
    EndChild(); SameLine();
    BeginChild("layout",{w*.64f-10,0},ImGuiChildFlags_Borders);
    static Layout l;
    static string error;
    static int last=-1;
    if(changed||last!=arch*10+packing){
        last=arch*10+packing;
        try{l=parse(source,arch?8:4,1<<packing);error.clear();}
        catch(const exception& e){error=e.what();}
    }
    if(error.empty())inspect(l,1<<packing,compact);
    else TextColored(amber,"%s",error.c_str());
    EndChild();End();
}
}

