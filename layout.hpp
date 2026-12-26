#pragma once
#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include <sstream>
#include <stdexcept>
namespace lens {
using namespace std;
struct Layout;
struct Field {
    string type, name, suffix;
    int bytes, alignment, id, offset{};
    shared_ptr<const Layout> child;
    int count{1},bits{-1},bit{};
};
struct Layout {
    string name, source;
    bool simple{true}, overlay{};
    vector<Field> fields;
    int size{}, alignment{1}, padding{};
    void arrange(bool compact) {
        if(compact && simple) stable_sort(fields.begin(), fields.end(), [](auto& a,auto& b){
            return a.alignment>b.alignment;
        });
        int payload=0,unit=0,used=0;
        size=0;
        for(auto& f:fields){
            if(f.bits==0){
                if(unit){
                    alignment=max(alignment,f.alignment);
                    size=(size+f.alignment-1)&-f.alignment;
                }
                f.offset=size;
                unit=used=0;
                continue;
            }
            if(!overlay&&f.bits>0&&unit==f.bytes&&used+f.bits<=8*unit){
                f.offset=size-unit;
                f.bit=used;
                used+=f.bits;
                continue;
            }
            unit=f.bits>0?f.bytes:0;
            used=max(0,f.bits);
            alignment=max(alignment,f.alignment);
            f.offset=overlay?0:(size+f.alignment-1)&-f.alignment;
            if(f.bytes>1048576-f.offset) throw runtime_error("Record exceeds 1 MiB");
            size=max(size,f.offset+f.bytes);
            payload=overlay?max(payload,f.bytes):payload+f.bytes;
        }
        size=(max(1,size)+alignment-1)&-alignment;
        padding=size-payload;
    }
};
class Parser {
    using Types=map<string,shared_ptr<const Layout>>;
    vector<string> tokens;
    size_t pos{};
    int ptr,pack;
    string peek()const {return pos<tokens.size()?tokens[pos]:"";}
    string take(){
        if(pos==tokens.size()) throw runtime_error("Incomplete declaration");
        return tokens[pos++];
    }
    bool accept(string s){if(peek()!=s)return false; ++pos;return true;}
    void expect(string s){if(!accept(s))throw runtime_error("Expected "+s+" near "+peek());}
    string identifier(){
        string s=take();
        if(isdigit((unsigned char)s.front())||s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=string::npos)
            throw runtime_error("Invalid identifier: "+s);
        return s;
    }
    int number(){
        auto t=take();
        if(t.size()>5||(t.size()>1&&t.front()=='0')||t.find_first_not_of("0123456789")!=string::npos)
            throw runtime_error("Expected decimal number (0..99999)");
        return stoi(t);
    }
    int scalar(string t)const{
        static const map<string,int> sizes{
            {"bool",1},{"char",1},{"short",2},{"int",4},{"long",4},{"float",4},
            {"double",8},{"wchar_t",2},{"int8_t",1},{"uint8_t",1},{"int16_t",2},
            {"uint16_t",2},{"int32_t",4},{"uint32_t",4},{"int64_t",8},{"uint64_t",8}
        };
        if(t.starts_with("unsigned ")||t.starts_with("signed "))t.erase(0,t.find(" ")+1);
        if(t=="long long")return 8;
        if(t.starts_with("std::"))t.erase(0,5);
        return sizes.contains(t)?sizes.at(t):t=="size_t"?ptr:0;
    }
    shared_ptr<Layout> record(Types visible,int depth,string name,bool overlay){
        if(depth>32)throw runtime_error("Nesting limit: 32");
        auto rec=make_shared<Layout>();
        auto& l=*rec;
        l.name=name;
        l.overlay=overlay;
        l.simple=!overlay;
        if(!name.empty())visible.erase(name);
        set<string> names,local;
        expect("{");
        while(!accept("}")){
            Field f{};
            f.id=int(l.fields.size());
            bool defined=false;
            bool isUnion=accept("union");
            if(isUnion||accept("struct")){
                f.type=peek()=="{"?"":identifier();
                if(peek()=="{"){
                    defined=true;
                    l.simple=false;
                    auto sub=record(visible,depth+1,f.type,isUnion);
                    if(!f.type.empty()){
                        if(!local.insert(f.type).second)throw runtime_error("Duplicate type: "+f.type);
                        visible[f.type]=sub;
                        if(accept(";"))continue;
                    }else f.type=isUnion?"union":"struct";
                    f.child=sub;
                }
            }else {
                f.type=take();
                if(f.type=="unsigned"||f.type=="signed"){
                    string sign=f.type;
                    f.type="int";
                    if(peek()=="char"||peek()=="short"||peek()=="long"||peek()=="int")f.type=take();
                    if(f.type=="long"&&accept("long"))f.type+=" long";
                    if(f.type!="char"&&f.type!="int")accept("int");
                    f.type=sign+" "+f.type;
                }else if(f.type=="long"&&accept("long"))f.type+=" long";
            }
            if(!defined&&visible.contains(f.type))f.child=visible.at(f.type);
            int n=scalar(f.type);
            if(peek()=="*"){
                n=ptr;
                f.child.reset();
                while(accept("*"))f.type+="*";
            }else if(f.child){
                n=f.child->size;
                l.simple=false;
            }
            if(!n)throw runtime_error("Unsupported or incomplete type: "+f.type);
            f.alignment=f.child?f.child->alignment:min(n,pack);
            bool unnamed=peek()==":";
            if(unnamed)f.name="<reserved "+to_string(f.id)+">";
            else if(defined&&peek()==";"&&f.child&&f.child->name.empty())
                f.name="<anonymous "+to_string(f.id)+">";
            else f.name=identifier();
            if(!names.insert(f.name).second)throw runtime_error("Duplicate field: "+f.name);
            if(accept("[")){
                f.count=number();
                if(!f.count||n>1048576/f.count)throw runtime_error("Invalid array size");
                f.suffix="["+to_string(f.count)+"]";
                expect("]");
            }
            f.bytes=n*f.count;
            if(accept(":")){
                if(f.child||!f.suffix.empty()||f.type.ends_with("*")||f.type=="double"||f.type=="float")
                    throw runtime_error("Bit-fields require an integer base");
                f.bits=number();
                if(f.bits>8*n||(!f.bits&&!unnamed))throw runtime_error("Invalid bit width");
                if(!f.bits)f.bytes=0;
                l.simple=false;
            }
            expect(";");
            if(f.id>=256)throw runtime_error("Limit: 256 fields");
            l.fields.push_back(f);
        }
        l.arrange(false);
        return rec;
    }
public:
    Parser(int p,int k):ptr(p),pack(k){}
    Layout run(const string& input){
        string clean,line;
        istringstream lines(input);
        while(getline(lines,line)){
            line=line.substr(0,line.find("//"));
            for(size_t i=0;i<line.size();++i){
                char c=line[i];
                if(c==':'&&line[i+1]==':'){clean+="::";++i;continue;}
                if(string("{};*[]:").find(c)!=string::npos)clean+=string(" ")+c+" ";
                else clean+=c;
            }
            clean+='\n';
        }
        istringstream in(clean);
        for(string t;in>>t;)tokens.push_back(t);
        Types types;
        shared_ptr<Layout> root;
        do{
            bool isUnion=accept("union");
            if(!isUnion)expect("struct");
            auto name=identifier();
            if(types.contains(name))throw runtime_error("Duplicate type: "+name);
            root=record(types,0,name,isUnion);
            types[name]=root;
            expect(";");
        }while(pos<tokens.size());
        root->source=input;
        root->simple&=types.size()==1;
        return *root;
    }
};
inline Layout parse(const string& s,int ptr,int pack){return Parser(ptr,pack).run(s);}
}


