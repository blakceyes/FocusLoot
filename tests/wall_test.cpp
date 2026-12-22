#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include "Routing.h"
#include "WallQuery.h"
#include "Hud.h"
#include "Layers.h"
#include <cstdlib>
#include <limits>

using namespace nativefocus;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); std::exit(1); } } while(false)
const Vector3 origin{10,20,3};
struct FakeWorld {
    struct Item {
        Vector3 pos{15,20,3};
        uint8_t kind=8,type=4;
        uint32_t serial=1;
        uint64_t model=0;
    } items[512];
    int size=1,calls=0;
    bool repeat=false;
    int collect(const Vector3* center,float distance,void** out,int cap) {
        CHECK(reinterpret_cast<uintptr_t>(center)%16==0 && cap==512 && distance<=20.f);
        ++calls;
        for (int i=0;i<size && i<cap;++i) out[i]=&items[i];
        if (repeat) out[1]=out[0];
        return size;
    }
    static const Item& get(const void* p) { return *static_cast<const Item*>(p); }
    uint8_t type(const void* p) { return get(p).type; }
    Vector3 position(const void* p) { return get(p).pos; }
    uint8_t classify(const void* p) { return get(p).kind; }
    uint32_t serial(const void* p) { return get(p).serial; }
    uint64_t model(const void* p) { return get(p).model; }
};
struct Display {
    Layers layers;
    bool onScreen=true;
    float aspect() { return 1.78f; }
    bool project(Vector3 p,float& x,float& y) { x=p.x/50.f;y=.5f;return onScreen; }
    void line(float,float,float,float,float,uint32_t) {}
    void text(const char*,float,float,float,uint32_t) {}
};
static void storefront() {
    FakeWorld world;
    WallQuery wall;
    Hud hud;
    Markers native;
    Display out;
    Options cfg;
    auto tick=[&](uint64_t now) {
        native.snapshot(hud.frame,now);
        wall.append(world,hud.frame,now,origin,155,cfg);
        return hud.render(out,{},origin,now).drawn;
    };
    world.size=2;
    world.items[1].pos.x+=.02f; // distinct items in a tight display case
    CHECK(tick(0)==2 && world.calls==1);
    CHECK(hud.frame.points[0].target==Target::Jewelry);
    const auto id=reinterpret_cast<uintptr_t>(&world.items[0]);
    CHECK(native.update(id,1,Target::Collection,world.items[0].pos,30));
    CHECK(tick(30)==2 && hud.frame.points[0].target==Target::Collection);
    CHECK(!native.update(id,1,Target::None,{},45));
    CHECK(tick(45)==2 && world.calls==1);
    out.onScreen=false;
    CHECK(tick(80)==0);
    out.onScreen=true;
    CHECK(tick(150)==2 && world.calls==2);
    CHECK(tick(1000)==2 && world.calls==3);
    const auto old=hud.frame.points[0].generation;
    ++world.items[0].serial;
    world.size=1;
    CHECK(tick(1150)==1 && hud.frame.points[0].generation!=old);
    world.size=0;
    CHECK(tick(1300)==0);
    world.size=2;
    world.repeat=true;
    CHECK(tick(1450)==1);
    Router router;
    CHECK(router.configure(true,true,true,cfg));
    CHECK(!router.configure(true,true,true,cfg));
    cfg.important=false;
    if (router.configure(true,true,true,cfg)) wall.reset();
    CHECK(tick(1460)==0);
    CHECK(router.configure(false,true,true,cfg));
    std::puts("PASS wall-only Focus entry, partial native overlap, clear, camera turn, pickup, reuse and filters");
}
static void filters() {
    constexpr uint64_t safe=0x5D0FC75B2979B549ull;
    CHECK(wallTarget(0,safe,{})==Target::Safe);
    CHECK(wallTarget(0,0x929462B02E2B6545ull,{})==Target::None);
    CHECK(wallTarget(0,0x19B6868FF30B2A5Cull,{})!=Target::None);
    CHECK(wallTarget(1,0,{})==Target::MoneyOrCode && wallTarget(2,0,{})==Target::Drug);
    CHECK(wallTarget(5,0,{})==Target::Collection && wallTarget(7,0,{})==Target::Collection);
    for (auto i:{3,4,6,9,255}) CHECK(wallTarget(i,safe,{})==Target::None);
    for (auto i:{0,1,2,5,7,8}) CHECK(wallTarget(i,safe,{false,false,false,false})==Target::None);
    FakeWorld world;
    WallQuery wall;
    Frame frame;
    world.size=5;
    world.items[1].type=2;
    world.items[2].pos.x=31;
    world.items[3].pos.x=std::numeric_limits<float>::quiet_NaN();
    world.items[4].pos={};
    wall.append(world,frame,0,origin,1000,{});
    CHECK(frame.count==1);
    frame.count=0;
    wall.append(world,frame,1,{9,20,3},5,{});
    CHECK(!frame.count);
    wall.append(world,frame,2,{},5,{});
    CHECK(!wall.count && world.calls==1);
    for (int invalid:{-1,513}) {
        world.size=invalid;
        wall.reset();
        wall.append(world,frame,10,origin,20,{});
        CHECK(!frame.count);
    }
    std::puts("PASS wall classes, scenery exclusions, bad coordinates, range and invalid result counts");
}
static void crowded() {
    FakeWorld world;
    WallQuery wall;
    Hud hud;
    Display out;
    world.size=512;
    world.items[511].pos.x=11;
    auto& frame=hud.frame;
    for (unsigned i=0;i<capacity;++i) frame.points[i]={{19,20,3},Target::Drug,i,i+1};
    frame.count=capacity;
    wall.append(world,frame,10,origin,60,{});
    CHECK(frame.count==frameCapacity && wall.stats.full==1);
    CHECK(std::any_of(frame.points.begin(),frame.points.end(),[](const Marker& m){return m.position.x==11;}));
    const auto result=hud.render(out,{60,16},origin,10);
    CHECK(result.drawn==16 && result.projected<=24);
    std::puts("PASS full spatial query plus native cache, nearby priority and projection budget");
}
int main() { storefront();filters();crowded(); }
