#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <atomic>
#include <cstdio>
#include <cwchar>
#include "nativecaller.h"
#include "Build.h"
#include "Routing.h"
#include "Menu.h"
#include "Hotkey.h"
#include "Layers.h"
#include "WallQuery.h"

KEROSENE_ADDON_MANIFEST("local.focusloot", "FocusLoot · 专注拾取", "3.1.3-test", 1);

namespace nativefocus {
using ResolvePed = void* (*)(const Entity*);
using Active = void* (*)(const void*);
using ModelInfo = const unsigned char* (*)(uint32_t);
HMODULE self{};
unsigned char* image{};
void* trampoline{};
Router router;
Menu menu;
Hud hud;
WallQuery wall;
bool useWallQuery=false;
Hotkey hotkey;
std::atomic<bool> togglePending{};
constexpr uint64_t playerId=0x6471F11FF69D8A77ull,playerCoords=0x6C660BB25792A0F9ull;
constexpr uint64_t toScreen=0x3374F13934AF2850ull,aspectRatio=0xF9F0FE6C20641BA6ull;
struct Display {
    Layers layers;
    float aspect() const { return vh::invoke<float>(aspectRatio); }
    bool project(Vector3 p,float& x,float& y) const {
        alignas(16) float u[4]={-1},v[4]={-1};
        if (!vh::invoke<BOOL>(toScreen,p,reinterpret_cast<Any>(u),reinterpret_cast<Any>(v))) return false;
        x=u[0];
        y=v[0];
        return true;
    }
    void line(float x1,float y1,float x2,float y2,float width,uint32_t rgba) const {
        drawLine(x1,y1,x2,y2,width,rgba);
    }
    void text(const char* s,float x,float y,float size,uint32_t rgba) const {
        drawText(s,x,y,size,rgba,1);
    }
} display;
DrawCounts totals{};
void report(const char* reason) {
    router.stats.report(reason,router.enabled.load(),logLine);
    auto& w=wall.stats;
    if (w.queries || w.added) {
        char line[180];
        std::snprintf(line,sizeof(line),"[FocusLoot] wall %s queries=%u objects=%u matched=%u added=%u full=%u",
                      reason,w.queries,w.objects,w.matched,w.added,w.full);
        logLine(line);
        w={};
    }
    if (totals.inRange) {
        char line[180];
        std::snprintf(line,sizeof(line),"[FocusLoot] HUD %s inRange=%u projected=%u drawn=%u",
                      reason,totals.inRange,totals.projected,totals.drawn);
        logLine(line);
        totals={};
    }
}
uint64_t modelOf(const void* object) noexcept {
    // Same bounded key lookup as GET_ENTITY_MODEL. Only for live objects
    // within a submission or a synchronous spatial query.
    auto* inst=field<const unsigned char*>(object,0x20);
    if (!inst) return 0;
    const auto slot=field<uint32_t>(inst,0x5c)&0x3fffffu;
    if (slot==0x3fffffu) return 0;
    auto* record=reinterpret_cast<ModelInfo>(image+0x4e929d0)(slot);
    return record ? field<uint64_t>(record,0x60) : 0;
}

struct FocusWorld {
    int collect(const Vector3* center,float radius,void** objects,int capacity) const {
        // Same object-only query and mask as the game's call at +0x302c824.
        using Collect=void (*)(const Vector3*,float,int*,int,void**,int);
        if (!field<const void*>(image,0xab56e38) || !field<const void*>(image,0xab7f650)) return 0;
        int n=0;
        reinterpret_cast<Collect>(image+objectsRva)(center,radius,&n,capacity,objects,0x10);
        return n;
    }
    uint8_t type(const void* obj) const { return field<uint8_t>(obj,0x30); }
    Vector3 position(const void* obj) const { return field<LocalPosition>(obj,0x70).world(); }
    uint32_t serial(const void* obj) const { return field<uint32_t>(obj,0x9c); }
    uint64_t model(const void* obj) const { return modelOf(obj); }
    uint8_t classify(const void* obj) const {
        using Classify=uint8_t (*)(const void*);
        return reinterpret_cast<Classify>(image+lootClassRva)(obj);
    }
} focusWorld;

__attribute__((noinline)) void onSubmit(void* manager,void* object,const void* raw) noexcept {
    const auto pc=reinterpret_cast<uintptr_t>(__builtin_return_address(0));
    auto submit=reinterpret_cast<Submit>(trampoline);
    router.dispatch(image+managerRva,pc-reinterpret_cast<uintptr_t>(image),manager,object,raw,submit,modelOf);
}

bool inFocus(const Entity& e) {
    // PLAYER_PED_ID and the same live reference resolver as the game.
    if (!e.a || !field<const void*>(image,0xab56e38)) return false;
    const auto p=reinterpret_cast<ResolvePed>(image+0x526e340)(&e);
    if (!p || p!=field<const void*>(image,0xab56e38)) return false;
    return reinterpret_cast<Active>(image+0x53cdb00)(p) ||
           reinterpret_cast<Active>(image+0x36a52d0)(p);
}
void key(DWORD k,WORD,BYTE,BOOL,BOOL alt,BOOL repeat,BOOL up) {
    if (k==VK_END && !up && !repeat && !alt) togglePending=true;
}
void unload() {
    menu.ready=false;
    menu.stop();
    router.focus.store(false);
    router.enabled.store(false);
    keyboardHandlerUnregister(key);
    hotkey.stop();
    display.layers.release();
    report("unload");
    // ViceHook owns the detour and removes it before the module is released.
}
bool keroseneChinese() {
    const auto module=GetModuleHandleW(L"Kerosene.asi");
    if (!module) return false;
    wchar_t path[MAX_PATH]{};
    const auto n=GetModuleFileNameW(module,path,MAX_PATH);
    auto* slash=n && n<MAX_PATH ? std::wcsrchr(path,L'\\') : nullptr;
    if (!slash || slash-path+23>=MAX_PATH) return false;
    std::wcscpy(slash+1,L"Kerosene\\settings.ini");
    std::FILE* file=::_wfopen(path,L"rb");
    if (!file) return false;
    const bool chinese=readHostLanguage(file);
    std::fclose(file);
    return chinese;
}
Defaults readSettings() {
    Defaults config;
    config.hostChinese=keroseneChinese();
    wchar_t path[MAX_PATH]{};
    const auto dll=GetModuleHandleW(L"ViceHook.dll");
    const auto n=dll ? GetModuleFileNameW(dll,path,MAX_PATH) : 0;
    auto* slash=n && n<MAX_PATH ? std::wcsrchr(path,L'\\') : nullptr;
    if (!slash || slash-path+16>=MAX_PATH) { config.enabled=0; return config; }
    std::wcscpy(slash+1,L"FocusLoot.ini");
    auto setting=[&](const wchar_t* name,int def=1) {
        return int(GetPrivateProfileIntW(L"FocusLoot",name,def,path));
    };
    config.enabled=setting(L"Enabled");
    config.cash=setting(L"Cash");
    config.drugs=setting(L"Drugs");
    config.important=setting(L"Important");
    config.safes=setting(L"Safes");
    config.strength=setting(L"NativeStrength",50);
    config.radius=setting(L"RadiusMeters",60);
    config.assist=setting(L"HudMarkers");
    config.limit=setting(L"HudLimit",12);
    config.distance=setting(L"HudDistance",0);
    config.layers=setting(L"HudLayers",0)!=0;
    config.wallQuery=setting(L"WallQuery")!=0;
    config.diamond=setting(L"HudDiamond",0);
    config.opacity=setting(L"HudOpacity",90);
    config.language=setting(L"Language",Automatic);
    return config;
}
bool validate() {
    if (getGameVersion()!=buildId) return false;
    for (auto id:{playerId,playerCoords,toScreen,aspectRatio}) if (!nativeExists(id)) return false;
    size_t bytes=0;
    image=static_cast<unsigned char*>(getGameImage(&bytes));
    if (!image || image!=getGameBase() || bytes<0xab56e38+sizeof(void*)) return false;
    const void* player=nullptr;
    if (!memRead(image+0xab56e38,&player,sizeof(player))) return false;
    const void* registry=nullptr;
    if (useWallQuery && (bytes<0xab7f650+sizeof(registry) ||
        !memRead(image+0xab7f650,&registry,sizeof(registry)))) useWallQuery=false;
    unsigned char scratch[1152]{};
    for (unsigned i=0;i<std::size(checks);++i) {
        const auto c=checks[i];
        if (i>=firstWallCheck && !useWallQuery) break;
        if (c.length>sizeof(scratch) || c.rva+c.length>bytes ||
            !memRead(image+c.rva,scratch,c.length) || fingerprint(scratch,c.length)!=c.hash) {
            if (i>=firstWallCheck) {
                useWallQuery=false;
                logLine("[FocusLoot] Wall query mismatch. Using native highlights only.");
                break;
            }
            char line[120];
            std::snprintf(line,sizeof(line),"[FocusLoot] Unrecognised native Focus routine at +%x",c.rva);
            logLine(line);
            return false;
        }
    }
    return true;
}
// Keep the import table compatible with the 0.14.2 loader.
template<class Fn>
void optionalExport(HMODULE dll,const char* name,Fn& fn) {
    const auto address=GetProcAddress(dll,name);
    static_assert(sizeof(fn)==sizeof(address));
    std::memcpy(&fn,&address,sizeof(fn));
}
void loadExtras(bool useLayers) {
    const auto dll=GetModuleHandleW(L"ViceHook.dll");
    if (!dll) return;
    optionalExport(dll,"inputClaim",hotkey.claim);
    optionalExport(dll,"inputRelease",hotkey.release);
    hotkey.start(self);
    if (!useLayers) return;
    auto& layers=display.layers;
    optionalExport(dll,"layerBegin",layers.begin);
    optionalExport(dll,"layerEnd",layers.end);
    optionalExport(dll,"layerDraw",layers.draw);
    optionalExport(dll,"layerFree",layers.freeLayer);
    logLine(layers.begin && layers.end && layers.draw && layers.freeLayer
        ? "[FocusLoot] Cached marker layers requested and supported."
        : "[FocusLoot] Marker layers unavailable. Using direct lines.");
}
bool start() {
    const auto settings=readSettings();
    useWallQuery=settings.wallQuery;
    menu.standalone(settings,GetModuleHandleW(L"Kerosene.asi")!=nullptr);
    if (!validate()) {logLine("[FocusLoot] native build mismatch. Original rendering retained.");return false;}
    const int id=hookInstall(self,image+submitRva,reinterpret_cast<void*>(&onSubmit),
                             &trampoline,expected,int(sizeof(expected)));
    if (id<=0 || !trampoline) {
        if (id>0) hookRemove(id);
        logLine("[FocusLoot] native mask hook unavailable. Original rendering retained.");
        return false;
    }
    loadExtras(settings.layers);
    keyboardHandlerRegister(key);
    unloadHandlerRegister(self,unload);
    menu.ready=true;
    char line[220]{};
    std::snprintf(line,sizeof(line),
        "[FocusLoot] 3.1.3-test hybrid ready. %s. End toggles. WallQuery=%d. Native HUD lifetime=%llu ms.",
        menu.mode==Menu::Mode::Standalone?"ViceHook standalone":"Kerosene addon",
        int(useWallQuery),static_cast<unsigned long long>(lifetimeMs));
    logLine(line);
    return true;
}
void script() {
    if (!start()) for (;;) scriptWait(1000);
    bool previous=false;
    ULONGLONG next=0;
    for (;;) {
        if (togglePending.exchange(false) && menu.running() && menu.enabled) {
            report("before-toggle");
            menu.bypass=!menu.bypass.load();
            logLine(menu.bypass?"[FocusLoot] Original mode":"[FocusLoot] Hybrid mode");
            showNotification(menu.toggleNotice());
        }
        // Bypass still runs configure() so delayed releases retain their ledger.
        const bool on=menu.on();
        alignas(16) const Entity player=on ? vh::invoke<Entity>(playerId) : Entity{};
        const bool active=on && inFocus(player);
        const bool overlay=on && menu.assist && !menu.clean;
        menu.active=active;
        const auto options=menu.options();
        if (router.configure(active,on,overlay,options)) wall.reset();
        const auto now=GetTickCount64();
        DrawCounts counts{};
        if (active && overlay) {
            router.snapshot(hud.frame,now);
            if (hud.frame.count || useWallQuery) {
                const auto pos=vh::invoke<Vector3>(playerCoords,player,FALSE);
                const auto appearance=menu.appearance();
                if (useWallQuery) wall.append(focusWorld,hud.frame,now,pos,appearance.radius,options);
                counts=hud.render(display,appearance,pos,now);
                totals.inRange+=counts.inRange;
                totals.projected+=counts.projected;
                totals.drawn+=counts.drawn;
            }
        }
        menu.drawn=counts.drawn;
        if (active && !previous) {
            logLine("[FocusLoot] native Focus entered.");
            next=now+5000;
        }
        if (active && now>=next) {report("sample");next=now+5000;}
        if (!active && previous) {report("ended");next=now+300;}
        if (!active && next && now>=next) {
            if (router.stats.restored.load()) report("cleanup");
            next=0;
        }
        previous=active;
        scriptWait(0);
    }
}
} // namespace nativefocus

extern "C" KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    if (!out || out->size<sizeof(*out)) return KEROSENE_BAD_ARG;
    const auto& m=kerosene_addon_manifest;
    out->abi_major=m.abi_major;
    out->abi_minor=m.abi_minor;
    out->flags=0;
    std::memcpy(out->id,m.id,sizeof(out->id));
    std::memcpy(out->name,m.name,sizeof(out->name));
    std::memcpy(out->version,m.version,sizeof(out->version));
    return KEROSENE_OK;
}
extern "C" KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    return nativefocus::menu.attach(api,nativefocus::readSettings());
}
extern "C" KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown() {
    nativefocus::menu.stop();
}

BOOL WINAPI DllMain(HMODULE module,DWORD reason,LPVOID reserved) {
    if (reason==DLL_PROCESS_ATTACH) {
        nativefocus::self=module;
        scriptRegister(module,nativefocus::script);
    }
    if (reason==DLL_PROCESS_DETACH && !reserved) scriptUnregister(module);
    return TRUE;
}
