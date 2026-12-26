#pragma once
#include "document.hpp"
namespace doc {
struct Project {
    string source;
    int arch,packing;
    bool compact;
};
inline Project load(const Path& file){
    string data=readText(file);
    auto end=data.find('\n');
    if(end==string::npos||end>80||data.size()-end-1>=capacity)throw runtime_error("Invalid project length");
    istringstream header(data.substr(0,end));
    Project p{};
    string magic,extra;
    int version;
    if(!(header>>magic>>version>>p.arch>>p.packing>>p.compact)||magic!="StructLens"||version!=1||
       p.arch<0||p.arch>1||p.packing<0||p.packing>3||(header>>extra))
        throw runtime_error("Invalid project or unsupported version");
    p.source=data.substr(end+1);
    erase(p.source,'\r');
    return p;
}
inline void save(const Path& file,const Project& p){
    string data="StructLens 1 "+to_string(p.arch)+" "+to_string(p.packing)+" "+to_string(p.compact)+"\n"+p.source;
    auto tmp=file;
    tmp+=L"."+to_wstring(GetCurrentProcessId())+L"."+to_wstring(GetTickCount64())+L".tmp";
    HANDLE handle=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(handle==INVALID_HANDLE_VALUE)throw runtime_error("Cannot create project in this folder");
    DWORD written=0;
    bool ok=WriteFile(handle,data.data(),DWORD(data.size()),&written,nullptr)&&written==data.size()&&FlushFileBuffers(handle);
    CloseHandle(handle);
    if(!ok||!MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(tmp.c_str());
        throw runtime_error("Project save failed");
    }
}
}
