#include "layout.hpp"
#include <cstddef>
struct Probe {char tag; void* data; short values[3]; double weight; char end;};
#pragma pack(push,2)
struct Packed {char tag; void* data; short values[3]; double weight; char end;};
#pragma pack(pop)
struct Point { char x; int y; };
struct Mesh { char tag; Point points[3]; struct Info {double z;} info; };
union Value { double d; char raw[9]; };
struct Envelope { char tag; union { Value data; int code; }; short end; };
int main(){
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
    for(auto invalid:{"struct X {int a; char a;};","struct X {int a[0];};","struct X {int a:3;};"}){
        try{lens::parse(invalid,8,8);return 4;}catch(const std::runtime_error&){}
    }
}


