#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include "Hotkey.h"
#include <cstdio>
#include <cstdlib>

#define CHECK(x) do { if (!(x)) { \
    std::fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); \
    std::exit(1); } } while (false)

static const HMODULE module=GetModuleHandleW(nullptr);
static int claims=0,releases=0,result=0;
static int claimKey(HMODULE self,const char* owner,const int* keys,int count,const char* label) {
    CHECK(self==module && !owner && keys && count==1 && keys[0]==VK_END);
    CHECK(label && *label);
    ++claims;
    return result;
}
static void releaseKey(int id) {
    CHECK(id>0 && id==result);
    ++releases;
}

int main() {
    nativefocus::Hotkey hotkey;
    hotkey.start(module);
    hotkey.stop();
    hotkey.claim=claimKey;
    hotkey.start(module);
    hotkey.release=releaseKey;
    hotkey.start(nullptr);
    CHECK(!claims && !releases);
    hotkey.start(module);
    hotkey.stop();
    CHECK(claims==1 && !releases);
    result=42;
    hotkey.start(module);
    hotkey.start(module);
    CHECK(claims==2 && !releases);
    hotkey.stop();
    hotkey.stop();
    CHECK(releases==1);
    result=57;
    hotkey.start(module);
    hotkey.stop();
    CHECK(claims==3 && releases==2);
    std::puts("PASS optional End key claim, rejected claim, idempotent release and restart");
}
