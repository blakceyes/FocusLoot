#pragma once
#include "Highlight.h"

namespace nativefocus {

// Like the current game's position getter. The two sectors are signed and
// occupy the fourth lane of the packed vector, not a fourth float.
struct LocalPosition {
    float x,y,z;
    int16_t sx,sy;
    Vector3 world() const noexcept { return {x+32.f*sx,y+32.f*sy,z}; }
};
static_assert(sizeof(LocalPosition)==16 && offsetof(LocalPosition,sx)==12);
inline bool validWorld(Vector3 p) {
    return loot::validPos(p) && (p.x!=0 || p.y!=0 || p.z!=0);
}

// No entity handles in a frame. Slot + generation identify a continuous
// stream of submissions and keep screen history separate across reuses.
constexpr unsigned buckets=16, ways=8, capacity=buckets*ways;
constexpr unsigned wallCapacity=64, frameCapacity=capacity+wallCapacity;
constexpr uint64_t lifetimeMs=240;
struct Marker {
    Vector3 position{};
    Target target=Target::None;
    unsigned slot=0;
    uint64_t generation=0;
    uintptr_t identity=0; // comparison only, never converted back to a pointer
    uint32_t serial=0;
};
struct Frame {
    std::array<Marker,frameCapacity> points{};
    unsigned count=0;
};
struct Markers {
    struct Entry {
        uintptr_t address=0; // comparison only
        uint32_t serial=0;
        uint64_t last=0;
        Marker point{};
        bool expired(uint64_t now) const { return now>=last && now-last>=lifetimeMs; }
    };
    std::array<Entry,capacity> entries{};
    unsigned count=0;
    uint64_t generation=0;
    void reset() noexcept {
        if (count) {
            for (auto& e:entries) e.address=0;
            count=0;
        }
    }
    void remove(Entry& e) noexcept {
        e.address=0;
        --count;
    }
    // Bounded to one bucket in a game callback. Never evict a live neighbour.
    bool update(uintptr_t address,uint32_t serial,Target target,Vector3 p,uint64_t now) noexcept {
        const bool add=target!=Target::None && validWorld(p);
        if (!address || (!count && !add)) return false;
        const auto first=((address>>5)^(address>>13)) % buckets * ways;
        Entry* free=nullptr;
        for (auto i=first;i<first+ways;++i) {
            auto& e=entries[i];
            if (e.address==address) {
                if (!add) { remove(e);return false; }
                if (e.serial==serial && e.point.target==target && !e.expired(now)) {
                    // Ignore tiny physics corrections relative to the last fixed
                    // anchor. A moving object still advances at its true position.
                    if (loot::dist2(p,e.point.position)>.015f*.015f) e.point.position=p;
                    e.last=now;
                    return true;
                }
                free=&e;
                break;
            }
            if (add && !free && (!e.address || e.expired(now))) free=&e;
        }
        if (!free) return false;
        if (!free->address) ++count;
        const unsigned slot=unsigned(free-entries.data());
        *free={address,serial,now,{p,target,slot,++generation,address,serial}};
        return true;
    }
    void snapshot(Frame& frame,uint64_t now) noexcept {
        frame.count=0;
        if (!count) return;
        for (auto& e:entries) if (e.address) {
            if (e.expired(now)) remove(e);
            else frame.points[frame.count++]=e.point;
        }
    }
};
} // namespace nativefocus
