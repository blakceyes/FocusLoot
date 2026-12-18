#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "Logic.h"

namespace nativefocus {
enum class Target : unsigned { None, MoneyOrCode, Drug, Collection, Jewelry, Safe, Clue };
struct Options {
    bool cash=true, drugs=true, boxes=true, important=true;
    float intensity=.5f;
};

// Only these bytes are consumed by the native mask manager. Padding lanes
// and queue fields are copied unchanged. Do not read past the final flag.
struct alignas(16) Mask {
    float rgba[4];
    float extras[2];
    unsigned char unused[8];
    float through;
    unsigned char queue[13];
};
constexpr size_t usedBytes=0x31;
static_assert(offsetof(Mask,through)==0x20 && offsetof(Mask,queue)==0x24);
static_assert(sizeof(Mask)==64 && alignof(Mask)==16);
enum class Source { Other, Focus, Registered, End, Clear };
inline Source sourceOf(uintptr_t address) {
    switch (address) {
    case 0x2801125: case 0x280211b: case 0x280218e: return Source::Focus;
    case 0x2813415: case 0x27fc13f: return Source::Registered;
    case 0x2800be5: case 0x2800c48: case 0x2800d1a: return Source::End;
    case 0x147971d: case 0x280715c: return Source::Clear;
    default:return Source::Other;
    }
}
inline bool empty(const Mask& m) {
    return m.rgba[0]==0 && m.rgba[1]==0 && m.rgba[2]==0 && m.rgba[3]==0 &&
           m.extras[0]==0 && m.extras[1]==0;
}
inline bool generic(const Mask& m) {
    return m.rgba[0]>0 && m.rgba[1]==0 && m.rgba[2]==0 && m.rgba[3]==0 &&
           m.extras[0]==0 && m.extras[1]==0;
}
inline Target fromModel(uint64_t model,const Options& cfg) {
    const auto* item=loot::lookup(model);
    if (!item) return Target::None;
    // Only called for objects already receiving a generic Focus highlight.
    if (item->kind==loot::Kind::Drug && cfg.drugs) return Target::Drug;
    if (item->extra) return Target::None;
    switch (loot::style(item->kind).group) {
    case loot::Boxes: return cfg.boxes ? Target::Safe : Target::None;
    case loot::Money: return cfg.cash ? Target::MoneyOrCode : Target::None;
    case loot::Valuables:return cfg.important ? Target::Clue : Target::None;
    default:return Target::None;
    }
}
inline Target category(const Mask& m,const Options& cfg,uint64_t key=0) {
    // The game multiplies all components by a changing fade. Compare
    // proportions against both playerfocus profiles, never raw colours.
    float x=m.rgba[0];
    if (!(x>.0001f && x<=1.f)) return Target::None;
    auto fits=[&](float y,float z,float w,float extra) {
        const float eps=x*.0005f;
        return std::abs(m.rgba[1]-x*y)<=eps && std::abs(m.rgba[2]-x*z)<=eps &&
               std::abs(m.rgba[3]-x*w)<=eps && m.extras[0]==0 &&
               std::abs(m.extras[1]-x*extra)<=eps;
    };
    if (cfg.drugs && fits(1.f/3,2.f/15,0,0)) return Target::Drug;
    if (cfg.cash && fits(0,0,1.f/3,0)) return Target::MoneyOrCode;
    if (cfg.important && (fits(0,0,0,7.f/15) || fits(0,0,0,.7f))) return Target::Collection;
    if (cfg.important && fits(0,7.f/15,0,8.f/15)) return Target::Jewelry;
    return generic(m) && key ? fromModel(key,cfg) : Target::None;
}

// Fixed storage, no entity pointer is ever dereferenced after its call.
// Protect the small ledger only, never hold a lock across the engine call.
struct Ledger {
    struct Entry { uintptr_t address=0; uint32_t serial=0; };
    std::array<std::array<Entry,8>,256> rows{};
    size_t count=0;
    bool update(uintptr_t address,uint32_t serial,bool add) {
        auto& row=rows[((address>>5)^(address>>13)) & 255u];
        Entry* available=nullptr;
        for (auto& e:row) {
            if (e.address==address) {
                bool match=e.serial==serial;
                if (!add) --count;
                e=add ? Entry{address,serial} : Entry{};
                return add || match;
            }
            if (!e.address) available=&e;
        }
        if (!add || !available) return false;
        *available={address,serial};
        ++count;
        return true;
    }
};

struct Decision {
    Target target=Target::None;
    bool restore=false;
    bool changed() const {return target!=Target::None || restore;}
};
inline Decision decide(Ledger& ledger, Source src, uintptr_t address,uint32_t serial,
                       const Mask& m,Target target) {
    if (!address || src==Source::Other) return {};
    bool display=src==Source::Focus || src==Source::Registered;
    if (display && target!=Target::None && m.through==0 && !empty(m)) {
        if (ledger.update(address,serial,true)) return {target,false};
        return {};
    }
    // An explicit intensity supersedes ours. The dedicated exit pass clears
    // colour with -1 (keep old intensity). Restore only our own zeroes.
    if (m.through>=0) ledger.update(address,serial,false);
    else if (m.through==-1.f && empty(m) && (src==Source::End || display) &&
             ledger.update(address,serial,false)) return {Target::None,true};
    return {};
}
inline void prepare(Mask& out,const Mask& in,Decision d,float intensity) {
    std::memcpy(&out,&in,usedBytes);
    if (d.changed()) out.through=d.restore?0.f:intensity;
}
} // namespace nativefocus
