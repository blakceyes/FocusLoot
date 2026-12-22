#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include "Routing.h"
#include "Hud.h"
#include "Layers.h"
#include <limits>
#include <cstdlib>

using namespace nativefocus;
#define CHECK(x) do { if (!(x)) { \
    std::fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); \
    std::exit(1); } } while (false)
constexpr float nanValue=std::numeric_limits<float>::quiet_NaN();
static bool closeEnough(float a,float b) { return std::abs(a-b)<.00001f; }
static Mask forwarded;
static int calls=0;
static void original(void*,void*,const void* data) {
    ++calls;
    std::memcpy(&forwarded,data,usedBytes);
}
static void routing() {
    Router router;
    Options cfg;
    router.configure(true,true,true,cfg);
    int manager=1,other=0;
    unsigned char object[0xa0]{};
    object[0x30]=4;
    object[0x9c]=5;
    LocalPosition local{2.75f,4.5f,-8.f,-12,19};
    Mask cash{},drug{},safe{},empty{},release{};
    cash.rgba[0]=.75f; cash.rgba[3]=.25f;
    drug.rgba[0]=.75f; drug.rgba[1]=.25f; drug.rgba[2]=.10f;
    safe.rgba[0]=.7f;
    release.through=-1;
    constexpr auto focus=0x2801125,reg=0x2813415,end=0x2800be5,clear=0x280715c;
    Frame frame;
    auto count=[&]() {
        router.snapshot(frame,GetTickCount64());
        return frame.count;
    };
    auto send=[&](int site,const Mask& input,bool foreign=false) {
        std::memcpy(object+0x70,&local,sizeof(local));
        calls=0;
        router.dispatch(&manager,site,foreign?&other:&manager,object,&input,original,
                        [](const void*) {return 0x5D0FC75B2979B549ull;});
        CHECK(calls==1);
    };
    send(focus,drug);
    CHECK(count()==1 && forwarded.through==.5f);
    auto first=frame.points[0];
    CHECK(first.position.x==-381.25f && first.position.y==612.5f && first.position.z==-8.f);
    CHECK(first.target==Target::Drug);
    local.x+=.005f;
    send(reg,drug);
    CHECK(count()==1 && frame.points[0].generation==first.generation);
    CHECK(frame.points[0].position.x==first.position.x);
    local.x+=.05f;
    send(focus,drug);
    CHECK(count()==1 && frame.points[0].position.x!=first.position.x);
    send(clear,empty,true);
    send(clear+1,empty);
    CHECK(count()==1);
    ++object[0x9c];
    send(focus,drug);
    CHECK(count()==1 && frame.points[0].generation!=first.generation);
    object[0x30]=2;
    send(focus,drug);
    CHECK(count()==0 && forwarded.through==0);
    object[0x30]=4;
    send(end,release);
    CHECK(forwarded.through==-1);
    for (int site:{focus,reg,clear,end}) {
        send(focus,safe);
        CHECK(count()==1 && frame.points[0].target==Target::Safe);
        send(site,empty);
        CHECK(count()==0);
    }
    send(focus,cash);
    CHECK(count()==1);
    send(end,release);
    CHECK(count()==0 && forwarded.through==0);
    send(focus,cash);
    cfg.cash=false;
    router.configure(true,true,true,cfg);
    CHECK(count()==0);
    send(focus,cash);
    CHECK(count()==0 && forwarded.through==0);
    send(focus,drug);
    CHECK(count()==1);
    router.configure(true,false,true,cfg);
    CHECK(count()==0);
    send(end,release);
    CHECK(forwarded.through==0);
    // The script stops polling Focus in bypass. A late release still restores once.
    router.configure(true,true,true,cfg);
    send(reg,drug);
    CHECK(count()==1 && forwarded.through==.5f);
    router.configure(false,false,false,cfg);
    CHECK(count()==0);
    send(end,release);
    CHECK(forwarded.through==0);
    send(end,release);
    CHECK(forwarded.through==-1);
    router.configure(true,true,false,cfg);
    send(reg,drug);
    CHECK(count()==0 && forwarded.through==.5f);
    cfg.intensity=0;
    router.configure(true,true,true,cfg);
    send(reg,drug);
    CHECK(count()==1 && forwarded.through==0);
    auto special=drug;
    special.through=.9f;
    send(reg,special);
    CHECK(count()==1 && forwarded.through==.9f);
    router.configure(false,true,true,cfg);
    CHECK(count()==0);
    router.configure(true,true,true,cfg);
    CHECK(count()==0);
    send(reg,drug);
    CHECK(count()==1);
    local.x=nanValue;
    send(reg,drug);
    CHECK(count()==0);
    local={};
    send(reg,drug);
    CHECK(count()==0);
    local.sx=32000;
    send(reg,drug);
    CHECK(count()==0);
    CHECK(router.stats.skipped.load()==3);
    std::puts("PASS live callback to HUD: signed sectors, identity, typed filtering, modes, clears, bad anchors and delayed cleanup");
}
static void cache() {
    Markers marks;
    Frame frame;
    for (unsigned i=1;i<=capacity;++i)
        CHECK(marks.update(uintptr_t(i)*32,i,Target::Drug,{1,2,3},100));
    CHECK(!marks.update(0x1000000,7,Target::Drug,{1,2,3},110));
    marks.snapshot(frame,100+lifetimeMs-1);
    CHECK(frame.count==capacity);
    CHECK(marks.update(32,1,Target::Drug,{1,2,3},200));
    marks.snapshot(frame,100+lifetimeMs);
    CHECK(frame.count==1 && marks.count==1);
    const auto generation=frame.points[0].generation;
    marks.snapshot(frame,200+lifetimeMs);
    CHECK(!frame.count && !marks.count);
    CHECK(marks.update(32,1,Target::Drug,{1,2,3},600));
    marks.snapshot(frame,600);
    CHECK(frame.count==1 && frame.points[0].generation!=generation);
    marks.reset();
    CHECK(!marks.count);
    std::puts("PASS bounded cache, per-object renewal, disappearance TTL and new generation after expiry");
}
struct Mock {
    Layers layers;
    float u=.5f,v=.5f,ratio=2.f;
    bool fail=false;
    unsigned lines=0,texts=0,queries=0,probes=0;
    float x0=0,y0=0,worldX=0;
    uint32_t rgba=0;
    char label[16]{};
    float aspect() {++queries; return ratio;}
    bool project(Vector3 p,float& x,float& y) {
        ++probes;
        worldX=p.x;
        x=u;
        y=v;
        return !fail;
    }
    void line(float x,float y,float,float,float width,uint32_t color) {
        CHECK(std::isfinite(x+y) && width>0);
        if (!lines) { x0=x; y0=y; rgba=color; }
        ++lines;
    }
    void text(const char* s,float,float,float,uint32_t) {
        std::snprintf(label,sizeof(label),"%s",s);
        ++texts;
    }
};
static void drawing() {
    Hud hud;
    Mock out;
    Appearance cfg;
    const Vector3 player{0,10,1};
    auto& point=hud.frame.points[0];
    point={{10,10,1},Target::Drug,1,1};
    hud.frame.count=1;
    auto render=[&](uint64_t time) {
        out.lines=out.texts=out.probes=0;
        return hud.render(out,cfg,player,time);
    };
    CHECK(render(0).drawn==1 && out.probes==1);
    CHECK(out.lines==8 && !out.texts && out.queries==1);
    CHECK(closeEnough(out.x0,.49475f) && closeEnough(out.y0,.4895f) && out.rgba==0xDEA4FFE6u);
    const float x0=out.x0;
    out.u+=.0001f;
    CHECK(render(20).drawn==1 && x0==out.x0);
    out.u+=.02f;
    CHECK(render(40).drawn==1 && closeEnough(out.x0,x0+.0201f));
    cfg.diamond=cfg.distance=true;
    cfg.opacity=50;
    point.target=Target::Safe;
    point.position.x=10.55f;
    CHECK(render(60).drawn==1 && out.lines==4 && out.texts==1 && out.rgba==0xFFD06A80u);
    CHECK(!std::strcmp(out.label,"10 m"));
    point.position.x=10.7f;
    CHECK(render(80).drawn==1 && !std::strcmp(out.label,"11 m"));
    ++point.generation;
    point.position.x=10.4f;
    CHECK(render(100).drawn==1 && !std::strcmp(out.label,"10 m"));
    cfg.distance=false;
    point.position.x=12.f;
    CHECK(render(105).drawn==1 && out.texts==0);
    cfg.distance=true;
    CHECK(render(110).drawn==1 && !std::strcmp(out.label,"12 m"));
    point.position.x=10.4f;
    cfg.radius=10;
    CHECK(render(120).projected==0 && !out.lines && !out.texts);
    point.position.x=10.f;
    CHECK(render(130).drawn==1 && out.queries==1);
    out.fail=true;
    CHECK(!render(150).drawn && !out.lines && !out.texts);
    out.fail=false;
    for (float u:{-1.f,1.01f,nanValue}) {
        out.u=u;
        CHECK(!render(200).drawn && !out.lines && !out.texts);
    }
    out.u=.5f;
    out.v=nanValue;
    CHECK(!render(300).drawn);
    out.v=.5f;
    out.ratio=nanValue;
    CHECK(render(1100).drawn==1 && out.queries==2 && hud.aspect==2.f);
    CHECK(hud.render(out,cfg,{},1101).projected==0);
    CHECK(color(Target::MoneyOrCode,100)==loot::mint && color(Target::Collection,100)==loot::sky);
    std::puts("PASS screen geometry, aspect cache, fixed anchors, hysteresis, colours, opacity, optional labels and invalid projection");
}
static void longRange() {
    Hud hud;
    Mock out;
    Appearance cfg;
    cfg.radius=1000;
    cfg.limit=1;
    cfg.distance=true;
    const Vector3 player{0,10,1};
    hud.frame.count=2;
    hud.frame.points[0]={{1,10,1},Target::Drug,0,1};
    hud.frame.points[1]={{1000.1f,10,1},Target::Drug,1,2};
    out.fail=true;
    const auto first=hud.render(out,cfg,player,0);
    CHECK(first.inRange==1 && first.projected==1 && !first.drawn);

    // A recent miss at 1 m yields even to a new point at the range limit.
    hud.frame.points[1].position.x=1000.f;
    out.fail=false;
    const auto second=hud.render(out,cfg,player,99);
    CHECK(second.inRange==2 && second.projected==1 && second.drawn==1);
    CHECK(out.worldX==1000.f && !std::strcmp(out.label,"1000 m"));
    CHECK(hud.render(out,cfg,player,100).drawn==1 && out.worldX==1.f);
}
static void budget() {
    Hud hud;
    Appearance cfg;
    cfg.radius=120;
    cfg.limit=99;
    Mock out;
    out.fail=true;
    const Vector3 player{0,10,1};
    hud.frame.count=60;
    for (unsigned i=0;i<hud.frame.count;++i)
        hud.frame.points[i]={{1.f+i,10,1},Target::Drug,i,i+1};
    auto counts=hud.render(out,cfg,player,0);
    CHECK(counts.inRange==60 && !counts.drawn && counts.projected==maxProjections);
    CHECK(out.worldX==maxProjections);
    out.fail=false;
    counts=hud.render(out,cfg,player,20);
    CHECK(counts.drawn==maxDrawn && out.lines==maxDrawn*8);
    CHECK(out.worldX==maxProjections+maxDrawn);
    cfg.limit=1;
    CHECK(hud.render(out,cfg,player,150).drawn==1 && out.worldX==1);
    hud.frame.points[1].position.x=.9f;
    CHECK(hud.render(out,cfg,player,160).drawn==1 && out.worldX==1);
    hud.frame.points[1].position.x=.1f;
    CHECK(hud.render(out,cfg,player,170).drawn==1 && out.worldX==.1f);
    std::puts("PASS projection budget, off-screen retry, hard draw limit and rank stability");
}
static void cachedGeometry() {
    Hud hud;
    Mock out;
    Appearance cfg;
    cfg.limit=16;
    cfg.distance=true;
    static int recordings=0,draws=0;
    out.layers.begin=[](int id){ ++recordings; return id?id:1; };
    out.layers.end=[](){};
    out.layers.draw=[](int id,float x,float y){
        CHECK(id==1 && x==.5f && y==.5f);
        ++draws;
    };
    out.layers.freeLayer=[](int id){ CHECK(id==1); };
    hud.frame.count=16;
    for (unsigned i=0;i<16;++i)
        hud.frame.points[i]={{1.f+i,10,1},Target::Drug,i,i+1};
    CHECK(hud.render(out,cfg,{0,10,1},0).drawn==16);
    CHECK(recordings==1 && out.lines==8 && draws==16 && out.texts==16);
    CHECK(closeEnough(out.x0,-.00525f) && closeEnough(out.y0,-.0105f));
    CHECK(hud.render(out,cfg,{0,10,1},16).drawn==16);
    CHECK(recordings==1 && out.lines==8 && draws==32 && out.texts==32);
    cfg.diamond=true;
    CHECK(hud.render(out,cfg,{0,10,1},32).drawn==16);
    CHECK(recordings==2 && out.lines==12 && draws==48 && out.texts==48);
    out.layers.release();
    std::puts("PASS cached HUD geometry, independent labels and shape changes");
}
static void crowded() {
    struct OnlyFarthest : Mock {
        unsigned count=0;
        bool project(Vector3 p,float& x,float& y) {
            return Mock::project(p,x,y) && p.x==float(count);
        }
    };
    for (unsigned count:{25u,49u,73u,97u,120u}) for (unsigned step:{16u,34u,50u,67u}) {
        Hud hud;
        OnlyFarthest out;
        out.count=count;
        Appearance cfg;
        cfg.radius=120;
        cfg.limit=16;
        hud.frame.count=count;
        for (unsigned i=0;i<count;++i)
            hud.frame.points[i]={{1.f+i,10,1},Target::Drug,i,i+1};
        bool found=false;
        for (unsigned tick=0;tick<300;++tick) {
            const auto result=hud.render(out,cfg,{0,10,1},tick*step);
            CHECK(result.projected<=maxProjections);
            if (result.drawn) found=true;
            if (found || tick>=6) CHECK(result.drawn==1);
        }
    }
    std::puts("PASS crowded HUD: far visible point discovered and continuously reprojected");
}
static void cameraTurn() {
    struct Turn : Mock {
        bool turned=false;
        float farthest=0;
        bool project(Vector3 p,float& x,float& y) {
            if (!turned && p.x>4 && p.x<91) return false;
            farthest=std::max(farthest,p.x);
            return Mock::project(p,x,y);
        }
    };
    for (unsigned change=25;change<50;++change) {
        Hud hud;
        Turn out;
        Appearance cfg;
        cfg.radius=120;
        cfg.limit=16;
        hud.frame.count=120;
        for (unsigned i=0;i<120;++i)
            hud.frame.points[i]={{1.f+i,10,1},Target::Drug,i,i+1};
        for (unsigned tick=0;tick<change+8;++tick) {
            out.turned=tick>=change;
            out.farthest=0;
            const auto result=hud.render(out,cfg,{0,10,1},tick*34);
            CHECK(result.projected<=maxProjections && result.drawn<=maxDrawn);
            if (tick>=change+3) CHECK(result.drawn==16 && out.farthest==16);
        }
    }
    std::puts("PASS fast camera turn: near markers replace distant ones at the draw cap");
}
int main() { routing();cache();drawing();longRange();budget();cachedGeometry();crowded();cameraTurn(); }
