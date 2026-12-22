#pragma once
#include <windows.h>
#include <atomic>
#include <cstdio>
#include "Markers.h"

namespace nativefocus {
using Submit = void (*)(void*,void*,const void*);

struct Stats {
    std::atomic<unsigned> primary{},registered{},coloured{},zero{},otherType{},restored{},nonzero{};
    std::atomic<unsigned> items[7]{};
    std::atomic<unsigned> anchored{},skipped{};
    void report(const char* reason,bool enabled,void (*output)(const char*)) {
        char line[360]{};
        std::snprintf(line,sizeof(line),
          "[FocusLoot] native %s on=%d direct=%u registered=%u coloured=%u zero=%u otherType=%u existing=%u moneyCode=%u drug=%u collectibles=%u jewelry=%u safe=%u clues=%u reset=%u anchored=%u skipped=%u",
          reason,int(enabled),primary.exchange(0),registered.exchange(0),coloured.exchange(0),
          zero.exchange(0),otherType.exchange(0),nonzero.exchange(0),items[1].exchange(0),items[2].exchange(0),
          items[3].exchange(0),items[4].exchange(0),items[5].exchange(0),items[6].exchange(0),restored.exchange(0),
          anchored.exchange(0),skipped.exchange(0));
        output(line);
    }
};

template<class T> T field(const void* p,size_t offset) noexcept {
    T v{};
    std::memcpy(&v,static_cast<const unsigned char*>(p)+offset,sizeof(v));
    return v;
}

struct Router {
    Options options{};
    std::atomic<bool> focus{false}, enabled{true};
    Stats stats{};
private:
    SRWLOCK ledgerLock=SRWLOCK_INIT;
    Ledger ledger{};
    Markers markers{};
    bool overlay=true;
    std::atomic<unsigned> revision{};
    std::atomic<bool> tracking{false};
    void updateTracking() noexcept {
        tracking.store(ledger.count!=0 || markers.count!=0,std::memory_order_release);
    }
public:
    // Script fiber only. Keep native cleanup ownership even after End or
    // leaving Focus: the game's matching release may arrive several frames later.
    bool configure(bool active,bool on,bool hud,const Options& cfg) noexcept {
        AcquireSRWLockExclusive(&ledgerLock);
        const bool changed=focus.load()!=active || enabled.load()!=on || hud!=overlay ||
            cfg.cash!=options.cash || cfg.drugs!=options.drugs ||
            cfg.important!=options.important || cfg.boxes!=options.boxes;
        if (changed) {
            ++revision;
            markers.reset();
            updateTracking();
        }
        options=cfg;
        overlay=hud;
        enabled.store(on);
        focus.store(active);
        ReleaseSRWLockExclusive(&ledgerLock);
        return changed;
    }
    void snapshot(Frame& frame,uint64_t now) noexcept {
        AcquireSRWLockExclusive(&ledgerLock);
        markers.snapshot(frame,now);
        updateTracking();
        ReleaseSRWLockExclusive(&ledgerLock);
    }
    // No native invocations, allocations, rendering, or script calls here.
    // Both immediate and deferred rendering consume the block during submit.
    template<class ModelLookup>
    void dispatch(void* expectedManager,uintptr_t site,void* manager,void* object,const void* raw,Submit submit, ModelLookup modelOf) noexcept {
        Source src=sourceOf(site);
        if (!object || !raw || src==Source::Other || manager!=expectedManager) {
            submit(manager,object,raw);
            return;
        }
        const bool display=(src==Source::Focus || src==Source::Registered);
        const auto before=revision.load(std::memory_order_acquire);
        const bool active=display && focus.load(std::memory_order_relaxed);
        if (!active && !tracking.load(std::memory_order_acquire)) {
            submit(manager,object,raw);
            return;
        }
        if (active) (src==Source::Focus ? stats.primary : stats.registered).fetch_add(1,std::memory_order_relaxed);
        // 4 is a game object. Never extend a ped, vehicle or generic scenery.
        const auto address=reinterpret_cast<uintptr_t>(object);
        if (field<uint8_t>(object,0x30)!=4) {
            if (active) ++stats.otherType;
            if (tracking.load(std::memory_order_acquire)) {
                AcquireSRWLockExclusive(&ledgerLock);
                markers.update(address,0,Target::None,{},0);
                ledger.update(address,0,false);
                updateTracking();
                ReleaseSRWLockExclusive(&ledgerLock);
            }
            submit(manager,object,raw);
            return;
        }
        const uint32_t serial=field<uint32_t>(object,0x9c);
        Mask mask;
        std::memcpy(&mask,raw,usedBytes);
        uint64_t key=0;
        bool eligible=false;
        if (active) {
            if (empty(mask)) ++stats.zero;
            else {
                ++stats.coloured;
                if (mask.through!=0.f) ++stats.nonzero;
                if (enabled.load(std::memory_order_relaxed)) {
                    if (generic(mask)) key=modelOf(object);
                    eligible=true;
                }
            }
        }
        AcquireSRWLockExclusive(&ledgerLock);
        const Target target=eligible && revision.load()==before && focus.load() && enabled.load()
                            ? category(mask,options,key) : Target::None;
        const float intensity=options.intensity;
        const auto nativeTarget=intensity>0.f ? target : Target::None;
        auto decision=decide(ledger,src,address,serial,mask,nativeTarget);
        if (overlay && target!=Target::None) {
            const Vector3 p=field<LocalPosition>(object,0x70).world();
            if (markers.update(address,serial,target,p,GetTickCount64())) ++stats.anchored;
            else ++stats.skipped;
        } else {
            // Explicit clears, spent objects, blank and unrelated masks remove
            // the matching slot now. Loss without a last call is handled by TTL.
            markers.update(address,serial,Target::None,{},0);
        }
        updateTracking();
        ReleaseSRWLockExclusive(&ledgerLock);
        if (!decision.changed()) {
            submit(manager,object,raw);
            return;
        }
        if (decision.restore) ++stats.restored;
        else ++stats.items[static_cast<unsigned>(decision.target)];
        alignas(16) Mask adjusted{};
        prepare(adjusted,mask,decision,intensity);
        submit(manager,object,&adjusted);
    }
};
} // namespace nativefocus
