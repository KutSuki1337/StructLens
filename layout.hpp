#pragma once
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <sstream>
#include <stdexcept>
namespace lens {
using namespace std;
struct Field {
    string type, name, suffix;
    int bytes, alignment, id, offset{};
};
struct Layout {
    string name;
    vector<Field> fields;
    int size{}, alignment{1}, padding{};
    void arrange(bool compact) {
        if(compact) stable_sort(fields.begin(), fields.end(), [](auto& a,auto& b){
            return a.alignment>b.alignment;
        });
        int payload=0;
        size=0;
        for(auto& f:fields){
            alignment=max(alignment,f.alignment);
            f.offset=(size+f.alignment-1)&-f.alignment;
            size=f.offset+f.bytes;
            payload+=f.bytes;
        }
        size=(max(1,size)+alignment-1)&-alignment;
        padding=size-payload;
    }
};
inline Layout parse(string input,int ptr,int pack){
    static const map<string,int> sizes{
        {"bool",1},{"char",1},{"short",2},{"int",4},{"long",4},{"float",4},
        {"double",8},{"wchar_t",2},{"int8_t",1},{"uint8_t",1},{"int16_t",2},
        {"uint16_t",2},{"int32_t",4},{"uint32_t",4},{"int64_t",8},{"uint64_t",8}
    };
    string clean,line;
    istringstream lines(input);
    while(getline(lines,line)){
        for(char c:line.substr(0,line.find("//"))){
            if(string("{};*[]").find(c)!=string::npos) clean+=string(" ")+c+" ";
            else clean+=c;
        }
        clean+='\n';
    }
    istringstream in(clean);
    string t;
    auto next=[&](){if(!(in>>t)) throw runtime_error("Incomplete declaration"); return t;};
    auto expect=[&](string s){if(next()!=s)throw runtime_error("Expected "+s);};
    auto identifier=[](string s){
        if(s.empty()||isdigit((unsigned char)s.front())||s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=string::npos)
            throw runtime_error("Invalid identifier: "+s);
        return s;
    };
    Layout l;
    expect("struct");
    l.name=identifier(next());
    expect("{");
    set<string> names;
    while(next()!="}"){
        string type=t;
        if(t.starts_with("std::")) t.erase(0,5);
        int n=sizes.contains(t)?sizes.at(t):t=="size_t"?ptr:0;
        next();
        if(t=="*"){
            n=ptr;
            do{type+="*"; next();}while(t=="*");
        }
        if(!n)throw runtime_error("Unsupported type: "+type);
        auto name=identifier(t);
        if(!names.insert(name).second)throw runtime_error("Duplicate field: "+name);
        int count=1;
        string suffix;
        if(next()=="["){
            next();
            if(t.size()>5||t.front()=='0'||t.find_first_not_of("0123456789")!=string::npos)
                throw runtime_error("Array length must be 1..99999");
            count=stoi(t);
            suffix="["+t+"]";
            expect("]");
            next();
        }
        if(t!=";")throw runtime_error("Expected ; after "+name);
        if(l.fields.size()>=256)throw runtime_error("Limit: 256 fields");
        l.fields.push_back({type,name,suffix,n*count,min(n,pack),int(l.fields.size())});
    }
    expect(";");
    if(in>>t)throw runtime_error("Only one structure per view");
    l.arrange(false);
    return l;
}
}
