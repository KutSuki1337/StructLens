#include "layout.hpp"
#define NOMINMAX
#include "project.hpp"
#include <cstddef>
struct Probe {char tag; void* data; short values[3]; double weight; char end;};
#pragma pack(push,2)
struct Packed {char tag; void* data; short values[3]; double weight; char end;};
#pragma pack(pop)
struct Point { char x; int y; };
struct Mesh { char tag; Point points[3]; struct Info {double z;} info; };
union Value { double d; char raw[9]; };
struct Envelope { char tag; union { Value data; int code; }; short end; };
struct Bits { unsigned a:3; int b:5; unsigned :2; unsigned c:22; unsigned d:2; char end; };
struct Barrier { unsigned char a:2; unsigned :0; char end; };
struct alignas(32) Aligned {char x; alignas(16) int y;};
struct Base {int id;};
class Extra {public: void* ptr;};
struct Derived: public Base, protected Extra {char flag;};
template<class T, int N> struct Buffer { T values[N]; char end; };
template<typename T> struct Wrapper { T value; };
namespace sample {
#include "examples/Particle.hpp"
}
int main(){
    auto examples=std::filesystem::path(__FILE__).parent_path()/"examples";
    auto imported=doc::header(doc::readText(examples/"Particle.hpp"));
    auto saved=doc::load(examples/"Particle.slens");
    if(imported!=saved.source||saved.arch!=1||saved.packing!=3)return 17;
    auto model=lens::parse(imported,sizeof(void*),8);
    sample::Particle particle{};
    if(model.size!=sizeof particle||model.alignment!=alignof(sample::Particle)||
       model.fields.at(1).offset!=(char*)&particle.position-(char*)&particle||
       model.fields.at(2).offset!=(char*)&particle.mass-(char*)&particle||
       model.fields.at(3).offset!=(char*)&particle.owner-(char*)&particle)return 18;
    auto file=std::filesystem::temp_directory_path()/("StructLens-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64())+".slens");
    doc::save(file,{"unfinished",0,3,false});
    doc::save(file,{"struct Test {\n int x;\n};",1,2,true});
    auto p=doc::load(file);
    std::filesystem::remove(file);
    if(p.source!="struct Test {\n int x;\n};"||!p.compact||p.arch!=1||p.packing!=2)return 16;
    auto h=doc::header("#ifndef ROW_H\r\n#define ROW_H\r\n#include <cstdint>\n/* block */ struct Row {std::uint32_t id;}; // test\n#endif\n");
    if(lens::parse(h,4,8).size!=4)return 14;
    try{doc::header("#pragma pack(1)\nstruct Z{};");return 15;}catch(const std::runtime_error&){}
    auto t=lens::parse("template<class T, int N> struct Buffer {T values[N]; char end;}; template<typename T> struct Wrapper {T value;}; template struct Wrapper<Buffer<double,3>>;",8,8);
    if(t.size!=sizeof(Wrapper<Buffer<double,3>>)||t.fields.at(0).child->fields.at(0).count!=3)return 12;
    auto nested=lens::parse("template<class T> struct Item {T v;}; struct Data {Item<int> a; Item<double> b;};",8,8);
    if(nested.size!=16||nested.fields[1].offset!=8)return 13;
    auto d=lens::parse("struct Base {int id;}; class Extra {public: void* ptr;}; struct Derived: public Base, protected Extra {char flag;};",sizeof(void*),8);
    Derived obj{};
    if(d.size!=sizeof(Derived)||d.alignment!=alignof(Derived)||d.fields.at(2).offset!=(char*)&obj.flag-(char*)&obj||!d.fields[0].child)return 11;
    auto al=lens::parse("struct alignas(32) Aligned {char x; alignas(16) int y;};",8,8);
    if(al.size!=sizeof(Aligned)||al.alignment!=alignof(Aligned)||al.fields[1].offset!=offsetof(Aligned,y))return 10;
    auto td=lens::parse("typedef unsigned long DWORD; typedef struct {DWORD x;} Key; using Ref = Key*; struct Row {Key k; Ref p;};",8,8);
    if(td.size!=16||td.fields[0].child->size!=4||td.fields[1].bytes!=8||td.simple)return 9;
    auto bits=lens::parse("struct Bits { unsigned a:3; int b:5; unsigned :2; unsigned c:22; unsigned d:2; char end; };",4,8);
    Bits probe{};
    probe.a=5;probe.b=3;probe.c=1;probe.d=2;
    auto raw=reinterpret_cast<unsigned char*>(&probe);
    if(bits.size!=sizeof(Bits)||bits.fields[5].offset!=offsetof(Bits,end)||bits.fields[3].bit!=10||bits.fields[4].offset!=4||raw[0]!=29||(raw[1]&4)!=4||(raw[4]&3)!=2)return 7;
    auto barrier=lens::parse("struct Barrier {unsigned char a:2; unsigned :0; char end;};",8,8);
    if(barrier.size!=sizeof(Barrier)||barrier.fields[2].offset!=offsetof(Barrier,end))return 8;
    auto e=lens::parse("union Value {double d; char raw[9];}; struct Envelope {char tag; union {Value data; int code;}; short end;};",sizeof(void*),8);
    auto u=e.fields[1].child;
    if(e.size!=sizeof(Envelope)||e.fields[1].offset!=offsetof(Envelope,data)||!u->overlay||u->size!=sizeof(Value)||u->fields[1].offset!=0)return 6;
    auto m=lens::parse("struct Point {char x; int y;}; struct Mesh {char tag; Point points[3]; struct Info {double z;} info;};",sizeof(void*),8);
    if(m.size!=sizeof(Mesh)||m.fields[1].offset!=offsetof(Mesh,points)||m.fields[1].child->fields[1].offset!=offsetof(Point,y)||m.fields[2].offset!=offsetof(Mesh,info))return 5;
    const char* src="struct Probe { char tag; void* data; short values[3]; double weight; char end; };";
    auto a=lens::parse(src,sizeof(void*),8);
    auto b=lens::parse(src,sizeof(void*),2);
    if(a.size!=sizeof(Probe)||a.alignment!=alignof(Probe)||a.fields[1].offset!=offsetof(Probe,data)||a.fields[3].offset!=offsetof(Probe,weight))return 1;
    if(b.size!=sizeof(Packed)||b.alignment!=alignof(Packed)||b.fields[3].offset!=offsetof(Packed,weight))return 2;
    a.arrange(true);
    if(a.size!=24)return 3;
    for(auto invalid:{"template<class T> struct Box {T x;}; struct Bad {Box<int, int> x;};","struct A {int i;}; struct B : virtual A {};","struct alignas(3) Bad {int x;};","struct X {int a; char a;};","struct X {int a[0];};","struct X {int a:33;};"}){
        try{lens::parse(invalid,8,8);return 4;}catch(const std::runtime_error&){}
    }
}
