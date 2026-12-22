#include "Layers.h"
#include <cstdio>
#include <initializer_list>
#include <cstdlib>

using nativefocus::Layers;
#define CHECK(x) do { if (!(x)) { \
    std::fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); \
    std::exit(1); } } while (false)

namespace {
constexpr uint32_t mint=0x63F2A8FF;
int live=0,begins=0,ends=0,recording=0,draws=0,direct=0,frees=0;
bool fail=false;
int begin(int id) {
    CHECK(!recording && id>=0 && id<=live);
    ++begins;
    if (fail) return -1;
    recording=id ? id : ++live;
    return recording;
}
void end() {
    CHECK(recording>0);
    ++ends;
    recording=0;
}
int lastId=0;
float actualX=0,actualY=0;
void draw(int id,float dx,float dy) {
    CHECK(!recording && id>0 && id<=live);
    lastId=id;
    actualX=dx;
    actualY=dy;
    ++draws;
}
void freeLayer(int id) {
    CHECK(!recording && id==frees+1);
    ++frees;
}
void paint(float x,float y) {
    if (recording) {
        CHECK(x==0 && y==0);
    } else {
        actualX=x;
        actualY=y;
        ++direct;
    }
}
}

int main() {
    Layers cache;

    auto show=[&](uint32_t rgba=mint,float aspect=2.f,bool diamond=false) {
        const int count=draws+direct;
        cache.marker(.1f,.8f,aspect,diamond,rgba,paint);
        CHECK(draws+direct==count+1 && actualX==.1f && actualY==.8f);
    };
    show();
    cache.begin=begin;
    cache.end=end;
    cache.draw=draw;
    show();
    CHECK(direct==2 && begins==0);
    cache.freeLayer=freeLayer;
    fail=true;
    show();
    show();
    CHECK(begins==1 && !ends && !draws && direct==4);
    fail=false;
    cache.newFrame();
    for (int i=0;i<16;++i) show();
    CHECK(ends==1 && draws==16 && live==1);
    cache.marker(1,0,2,false,mint,paint);
    CHECK(lastId==1 && actualX==1 && actualY==0 && draws==17);
    show(mint-1);
    CHECK(direct==5 && ends==1);
    for (uint32_t c:{0xFFD06AFFu,0xDEA4FFFFu,0x75DFFFFFu}) show(c);
    show(0xFFFFFFFF);
    CHECK(live==4 && lastId==4 && direct==6);
    cache.newFrame();
    show(mint-1);
    CHECK(ends==5 && lastId==1);
    cache.newFrame();
    show(mint-1,1.5f);
    CHECK(ends==6 && lastId==1);
    cache.newFrame();
    fail=true;
    show(mint-1,1.5f,true);
    CHECK(ends==6 && direct==7);
    show(mint-1,1.5f);
    CHECK(ends==6 && lastId==1 && direct==7);
    fail=false;
    cache.newFrame();
    show(mint-1,1.5f,true);
    CHECK(ends==7 && lastId==1 && live==4);
    cache.release();
    cache.release();
    CHECK(frees==4);
    std::puts("PASS layer reuse, translation, style changes, fallback and unload");
}
