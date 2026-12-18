#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include "Routing.h"
#include <cstdlib>

using namespace nativefocus;

#define CHECK(x) do { if (!(x)) { \
    std::fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); \
    std::exit(1); } } while (false)

struct Sink {
    unsigned times=0;
    void* manager=nullptr;
    void* object=nullptr;
    const void* input=nullptr;
    bool copy=false;
    Mask out{};
} sink;
static void original(void* manager,void* object,const void* block) {
    ++sink.times;
    sink.manager=manager;
    sink.object=object;
    sink.copy=(block!=sink.input);
    if (block) {
        CHECK((uintptr_t(block)&15)==0);
        std::memcpy(&sink.out,block,usedBytes);
    }
}
static int lookups=0;
static uint64_t safeKey(const void*) {
    ++lookups;
    return 0x5D0FC75B2979B549ull;
}
static unsigned reports=0;
static void logTest(const char* line) {
    CHECK(std::strstr(line,"native test on=1"));
    CHECK(std::strstr(line,reports?" drug=0 ":" drug=5 "));
    CHECK(std::strstr(line,reports?" safe=0 ":" safe=1 "));
    CHECK(std::strstr(line,reports?" reset=0":" reset=2"));
    ++reports;
}
int main() {
    Router router;
    int correct{}, foreign{};
    unsigned char obj[0xa0]{};
    obj[0x30]=4;
    obj[0x9c]=27;
    Mask drug{};
    drug.rgba[0]=.75f; drug.rgba[1]=.25f; drug.rgba[2]=.1f;
    drug.queue[0]=2; drug.queue[12]=1;
    Mask clear{};
    clear.through=-1.f;
    Mask blank{}, box{};
    box.rgba[0]=.5f;
    auto send=[&](uintptr_t site,const Mask& in, float expected, bool other=false) {
        Mask before{};
        std::memcpy(&before,&in,usedBytes);
        void* mgr=other?&foreign:&correct;
        sink={};
        sink.input=&in;
        router.dispatch(&correct,site,mgr,obj,&in,original,safeKey);
        CHECK(sink.times==1 && sink.manager==mgr && sink.object==obj);
        CHECK(std::memcmp(&before,&in,usedBytes)==0);
        CHECK(sink.copy==(in.through!=expected));
        before.through=expected;
        CHECK(std::memcmp(&before,&sink.out,usedBytes)==0);
    };
    constexpr auto direct=0x2801125, shared=0x2813415, exitSite=0x2800be5;
    send(direct,drug,0);
    router.focus=true;
    send(direct,drug,0,true);
    send(direct+1,drug,0);
    for (auto type:{1,2,3,5}) {
        obj[0x30]=type;
        send(direct,drug,0);
    }
    obj[0x30]=4;
    send(direct,drug,.5f);
    send(shared,drug,.5f);
    router.enabled=false;
    send(direct,drug,0);
    send(exitSite,clear,-1);
    send(shared,box,0);
    router.enabled=true;
    router.options.intensity=.75f;
    send(shared,drug,.75f);
    router.focus=false;
    send(exitSite,clear,0);
    send(exitSite,clear,-1);
    router.focus=true;
    send(direct,drug,.75f);
    obj[0x9c]=28;
    send(exitSite,clear,-1);
    send(direct,drug,.75f);
    send(direct,blank,0);
    send(exitSite,clear,-1);
    auto special=drug;
    special.through=.8f;
    send(direct,special,.8f);
    CHECK(lookups==0);
    send(direct,box,.75f);
    CHECK(lookups==1);
    router.enabled=false;
    send(shared,clear,0);
    router.enabled=true;
    send(exitSite,clear,-1);
    sink={};
    router.dispatch(&correct,direct,&correct,nullptr,nullptr,original,safeKey);
    CHECK(sink.times==1 && !sink.copy);
    router.stats.report("test",true,logTest);
    router.stats.report("test",true,logTest);
    CHECK(reports==2);
    std::puts("PASS live dispatch logic: single forwarding, ownership, manager, type, switches, late cleanup, stats");
}
