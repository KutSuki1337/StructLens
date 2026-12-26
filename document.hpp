#pragma once
#include <windows.h>
#include <commdlg.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <stdexcept>
#pragma comment(lib,"comdlg32.lib")
namespace doc {
using namespace std;
using Path=filesystem::path;
constexpr size_t capacity=262144;
inline string readText(const Path& path){
    ifstream in(path,ios::binary|ios::ate);
    auto length=in.tellg();
    if(length<0||length>streamoff(capacity+128))throw runtime_error("Cannot read file or file too large");
    string s(size_t(length),'\0');
    in.seekg(0);
    if(!in.read(s.data(),s.size()))throw runtime_error("File read failed");
    if(s.starts_with("\xef\xbb\xbf"))s.erase(0,3);
    if(s.empty()||s.find('\0')!=string::npos||!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0))
        throw runtime_error("Expected a UTF-8 file");
    return s;
}
inline string header(string s){
    string clean;
    bool block=false;
    for(size_t i=0;i<s.size();++i){
        if(block){
            if(s[i]=='*'&&s[i+1]=='/'){++i;block=false;}
            else if(s[i]=='\n')clean+='\n';
        }else if(s[i]=='/'&&s[i+1]=='*'){block=true;++i;clean+=' ';}
        else if(s[i]=='/'&&s[i+1]=='/'){
            while(i<s.size()&&s[i]!='\n')++i;
            clean+='\n';
        }else if(s[i]!='\r')clean+=s[i];
    }
    if(block)throw runtime_error("Unclosed block comment");
    string result,line,guard;
    bool defined=false,closed=false;
    istringstream lines(clean);
    while(getline(lines,line)){
        istringstream words(line);
        string first,key,extra;
        if(!(words>>first))continue;
        if(closed)throw runtime_error("Unexpected text after include guard");
        if(first.starts_with("#")){
            words>>key;
            if(first=="#pragma"&&key=="once")continue;
            if(first=="#include"&&(key=="<cstdint>"||key=="<stdint.h>"||key=="<cstddef>"||key=="<stddef.h>"))continue;
            if(first=="#ifndef"&&guard.empty()&&result.empty()&&!key.empty()){guard=key;continue;}
            if(first=="#define"&&!guard.empty()&&key==guard&&!defined&&!(words>>extra)){defined=true;continue;}
            if(first=="#endif"&&defined){closed=true;continue;}
            throw runtime_error("Unsupported directive: "+line);
        }
        result+=line+"\n";
    }
    if(!guard.empty()&&!closed)throw runtime_error("Incomplete include guard");
    if(result.empty()||result.size()>=capacity)throw runtime_error("Empty or oversized header");
    return result;
}
inline Path choose(HWND owner,const wchar_t* filter,bool save=false){
    wchar_t file[32768]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof(dialog);
    dialog.hwndOwner=owner;
    dialog.lpstrFilter=filter;
    dialog.lpstrFile=file;
    dialog.nMaxFile=32768;
    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(save)dialog.lpstrDefExt=L"slens";
    if(save?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog))return file;
    if(CommDlgExtendedError())throw runtime_error("File dialog failed");
    return {};
}
}
