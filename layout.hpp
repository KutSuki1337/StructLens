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
    map<string,string> aliases;
    struct Pattern {
        vector<string> params,body;
        bool overlay{};
    };
    map<string,Pattern> patterns;
    map<string,shared_ptr<const Layout>> instances;
    set<string> pending;
    int expansions{};
    void pattern(){
        Pattern def;
        expect("<");
        do{
            if(!accept("class")&&!accept("typename")&&!accept("int")&&!accept("size_t")&&!accept("std::size_t")){
                expect("unsigned");accept("int");
            }
            def.params.push_back(identifier());
        }while(accept(","));
        expect(">");
        def.overlay=accept("union");
        if(!def.overlay&&!accept("class"))expect("struct");
        auto key=identifier();
        int braces=0;
        while(peek()!=";"||braces){
            auto t=take();
            if(t=="{")++braces;
            if(t=="}"&&--braces<0)throw runtime_error("Unbalanced template");
            def.body.push_back(t);
        }
        expect(";");
        if(!patterns.emplace(key,move(def)).second)throw runtime_error("Duplicate template");
    }
    void arguments(string& t){
        if(!patterns.contains(t)||!accept("<"))return;
        t+="<";
        int level=1;
        while(level){
            auto token=take();
            if(token=="<")++level;
            if(token==">")--level;
            if(t.size()>2048)throw runtime_error("Template argument too long");
            if(isalnum((unsigned char)t.back())&&isalnum((unsigned char)token.front()))t+=" ";
            t+=token;
        }
    }
    shared_ptr<const Layout> specialize(const string& type,const Types& visible,int depth){
        if(instances.contains(type))return instances.at(type);
        if(++expansions>256||depth>32||!pending.insert(type).second)
            throw runtime_error("Recursive or excessive template expansion");
        auto split=type.find('<');
        const auto& def=patterns.at(type.substr(0,split));
        map<string,vector<string>> args;
        size_t index=0;
        int level=0;
        string token;
        auto emit=[&]{
            if(index>=def.params.size())throw runtime_error("Excess template arguments");
            if(!token.empty())args[def.params[index]].push_back(token);
            token.clear();
        };
        for(char c:type.substr(split+1,type.size()-split-2)){
            if(c==','&&!level){emit();++index;continue;}
            if(c=='<')++level;
            if(c=='>')--level;
            if(string(" <>,*").find(c)!=string::npos){
                emit();
                if(c!=' '){token=c;emit();}
            }else token+=c;
        }
        emit();
        if(index+1!=def.params.size()||args.size()!=def.params.size())throw runtime_error("Missing template arguments");
        auto saved=move(tokens);
        auto cursor=pos;
        tokens.clear();pos=0;
        for(auto& t:def.body){
            if(args.contains(t))tokens.insert(tokens.end(),args[t].begin(),args[t].end());
            else tokens.push_back(t);
            if(tokens.size()>32768)throw runtime_error("Template too large");
        }
        auto layout=record(visible,depth,type,def.overlay);
        if(pos!=tokens.size())throw runtime_error("Unexpected template body");
        tokens=move(saved);pos=cursor;
        pending.erase(type);
        return instances[type]=layout;
    }
    string typeName(){
        string t=take();
        arguments(t);
        if(aliases.contains(t))return aliases.at(t);
        if(t=="unsigned"||t=="signed"){
            string sign=t;
            t="int";
            if(peek()=="char"||peek()=="short"||peek()=="long"||peek()=="int")t=take();
            if(t=="long"&&accept("long"))t+=" long";
            if(t!="char"&&t!="int")accept("int");
            t=sign+" "+t;
        }else if(t=="long"&&accept("long"))t+=" long";
        return t;
    }
    void alias(string name,string type){
        if(name!=type&&!aliases.emplace(name,type).second)
            throw runtime_error("Duplicate alias: "+name);
    }
    void simpleAlias(bool usingSyntax){
        string name;
        if(usingSyntax){name=identifier();expect("=");}
        if(peek()=="struct"||peek()=="union")take();
        auto type=typeName();
        while(accept("*"))type+="*";
        if(!usingSyntax)name=identifier();
        expect(";");
        alias(name,type);
    }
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
    int alignmentSpec(const Types& types){
        int result=0;
        while(accept("alignas")){
            expect("(");
            int a;
            if(!peek().empty()&&isdigit((unsigned char)peek()[0]))a=number();
            else{
                auto t=typeName();
                a=types.contains(t)?types.at(t)->alignment:scalar(t);
                if(!a)throw runtime_error("Unknown alignment type: "+t);
            }
            if(a>8192||(a&(a-1)))throw runtime_error("Alignment must be a power of two up to 8192");
            result=max(result,a);
            expect(")");
        }
        return result;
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
    shared_ptr<Layout> record(Types visible,int depth,string name,bool overlay,int align=0){
        if(depth>32)throw runtime_error("Nesting limit: 32");
        auto rec=make_shared<Layout>();
        auto& l=*rec;
        l.name=name;
        l.overlay=overlay;
        l.simple=!overlay&&!align;
        l.alignment=max(1,align);
        if(!name.empty())visible.erase(name);
        auto outerAliases=aliases;
        set<string> names,local;
        auto access=[&]{return accept("public")||accept("private")||accept("protected");};
        if(accept(":")){
            if(overlay)throw runtime_error("A union cannot inherit");
            l.simple=false;
            set<const Layout*> bases;
            do{
                access();
                if(peek()=="virtual")throw runtime_error("Virtual bases require compiler ABI data");
                auto base=typeName();
                if(base.find('<')!=string::npos)visible[base]=specialize(base,visible,depth+1);
                if(!visible.contains(base)||visible.at(base)->overlay)
                    throw runtime_error("Expected a complete base class: "+base);
                auto child=visible.at(base);
                if(child->fields.empty())throw runtime_error("Empty base optimization is unsupported");
                if(!bases.insert(child.get()).second)throw runtime_error("Duplicate base: "+base);
                if(l.fields.size()>=256)throw runtime_error("Too many bases");
                Field f{};
                f.type=base;
                f.name="base "+base;
                f.id=int(l.fields.size());
                f.child=child;
                f.bytes=child->size;
                f.alignment=child->alignment;
                l.fields.push_back(f);
            }while(accept(","));
        }
        expect("{");
        while(!accept("}")){
            if(access()){expect(":");continue;}
            if(peek()=="virtual")throw runtime_error("Virtual members require compiler ABI data");
            if(peek()=="typedef"||peek()=="using"){
                simpleAlias(take()=="using");
                l.simple=false;
                continue;
            }
            bool aligned=peek()=="alignas";
            int memberAlign=alignmentSpec(visible);
            if(aligned)l.simple=false;
            Field f{};
            f.id=int(l.fields.size());
            bool defined=false;
            bool isUnion=accept("union");
            if(isUnion||accept("struct")||accept("class")){
                int childAlign=alignmentSpec(visible);
                f.type=peek()=="{"?"":identifier();
                if(peek()=="{"||peek()==":"){
                    defined=true;
                    l.simple=false;
                    auto sub=record(visible,depth+1,f.type,isUnion,childAlign);
                    if(!f.type.empty()){
                        if(!local.insert(f.type).second)throw runtime_error("Duplicate type: "+f.type);
                        visible[f.type]=sub;
                        if(accept(";"))continue;
                    }else f.type=isUnion?"union":"struct";
                    f.child=sub;
                }
            }else {
                f.type=typeName();
            }
            if(!defined&&visible.contains(f.type))f.child=visible.at(f.type);
            if(!defined&&peek()!="*"&&!f.type.ends_with("*")&&f.type.find('<')!=string::npos)
                f.child=specialize(f.type,visible,depth+1);
            int n=f.type.ends_with("*")?ptr:scalar(f.type);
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
            if(memberAlign&&memberAlign<f.alignment)throw runtime_error("alignas cannot weaken alignment");
            f.alignment=max(memberAlign,f.alignment);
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
                if(aligned||f.child||!f.suffix.empty()||f.type.ends_with("*")||f.type=="double"||f.type=="float")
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
        aliases=move(outerAliases);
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
                if(string("{};*[]:=(),<>").find(c)!=string::npos)clean+=string(" ")+c+" ";
                else clean+=c;
            }
            clean+='\n';
        }
        istringstream in(clean);
        for(string t;in>>t;)tokens.push_back(t);
        Types types;
        shared_ptr<Layout> root;
        bool preserve=false;
        do{
            if(accept("template")){
                preserve=true;
                if(peek()=="<"){pattern();continue;}
                if(!accept("class"))expect("struct");
                auto spec=typeName();
                if(spec.find('<')==string::npos)throw runtime_error("Expected a template specialization");
                root=make_shared<Layout>(*specialize(spec,types,1));
                expect(";");
                continue;
            }
            if(accept("using")){simpleAlias(true);preserve=true;continue;}
            bool td=accept("typedef");
            if(td){
                preserve=true;
                if((peek()!="struct"&&peek()!="union")||
                    (pos+2<tokens.size()&&tokens[pos+1]!="{"&&tokens[pos+2]!="{")){
                    simpleAlias(false);continue;
                }
            }
            bool isUnion=accept("union");
            if(!isUnion&&!accept("class"))expect("struct");
            if(peek()=="alignas")preserve=true;
            int recordAlign=alignmentSpec(types);
            auto name=td&&peek()=="{"?string{}:identifier();
            if(types.contains(name))throw runtime_error("Duplicate type: "+name);
            root=record(types,0,name,isUnion,recordAlign);
            if(td){
                auto label=identifier();
                if(name.empty())root->name=name=label;
                else alias(label,name);
            }
            types[name]=root;
            expect(";");
        }while(pos<tokens.size());
        if(!root)throw runtime_error("Add a record definition");
        root->simple&=!preserve;
        root->source=input;
        root->simple&=types.size()==1;
        return *root;
    }
};
inline Layout parse(const string& s,int ptr,int pack){return Parser(ptr,pack).run(s);}
}
