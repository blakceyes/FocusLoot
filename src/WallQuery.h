#pragma once
#include "Markers.h"

namespace nativefocus {
// Low byte of the game's Focus loot classification, before camera culling.
// The mapping is shared with the game's Focus profile selector at +0x28023f0.
inline Target wallTarget(uint8_t kind,uint64_t model,const Options& cfg) {
    switch (kind) {
    case 1:return cfg.cash ? Target::MoneyOrCode : Target::None;
    case 2:return cfg.drugs ? Target::Drug : Target::None;
    case 5:case 7:return cfg.important ? Target::Collection : Target::None;
    case 8:return cfg.important ? Target::Jewelry : Target::None;
    case 0: {
        // Safes have no dedicated Focus class. Avoid unconfirmed scenery,
        // used cash and generic props when there is no native highlight.
        const auto* item=loot::lookup(model);
        if (!item || item->extra) return Target::None;
        if (loot::style(item->kind).group==loot::Boxes) return cfg.boxes ? Target::Safe : Target::None;
        if (!item->priced) return Target::None;
        return fromModel(model,cfg);
    }
    default:return Target::None; // weapons, improvised weapons and unknown groups
    }
}

struct WallQuery {
    static constexpr int maxObjects=512;
    static constexpr float maxDistance=20.f;
    static constexpr uint64_t interval=150;
    struct Stats { unsigned queries=0,objects=0,matched=0,added=0,full=0; } stats;
    std::array<Marker,wallCapacity> points{};
    unsigned count=0;
    uint64_t next=0,generation=0;
    void reset() { count=0; next=0; }

    // Script fiber only. Keep the engine's object list local to this call.
    // A replacement snapshot also drops objects that were picked up or unloaded.
    template<class World>
    void sample(World& world,Vector3 player,float distance,const Options& options) {
        alignas(16) Vector3 center=player;
        void* objects[maxObjects]{};
        const int n=world.collect(&center,distance,objects,maxObjects);
        ++stats.queries;
        const auto oldCount=count;
        count=0;
        if (n<0 || n>maxObjects) return;
        stats.objects+=n;
        if (n==maxObjects) ++stats.full;
        for (int i=0;i<n;++i) {
            const auto* object=objects[i];
            if (!object || world.type(object)!=4) continue;
            const Vector3 pos=world.position(object);
            const float d2=loot::dist2(player,pos);
            if (!validWorld(pos) || d2>distance*distance) continue;
            const auto kind=world.classify(object);
            const auto target=wallTarget(kind,kind ? 0 : world.model(object),options);
            if (target==Target::None) continue;
            const auto id=reinterpret_cast<uintptr_t>(object);
            auto end=points.begin()+count;
            if (std::any_of(points.begin(),end,[&](const Marker& m){return m.identity==id;})) continue;
            ++stats.matched;
            unsigned slot=count;
            if (count==wallCapacity) {
                auto farthest=std::max_element(points.begin(),end,[&](const Marker& a,const Marker& b) {
                    return loot::dist2(player,a.position)<loot::dist2(player,b.position);
                });
                if (loot::dist2(player,farthest->position)<=d2) continue;
                slot=unsigned(farthest-points.begin());
            } else ++count;
            auto& m=points[slot];
            const auto serial=world.serial(object);
            const bool same=slot<oldCount && m.identity==id && m.serial==serial && m.target==target;
            m={pos,target,capacity+slot,same?m.generation:++generation,id,serial};
        }
    }

    // Only append to a fresh native snapshot. A native marker for the same
    // object wins, even if its category or position changed since sampling.
    template<class World>
    void append(World& world,Frame& frame,uint64_t now,Vector3 player,int radius,const Options& options) {
        if (!validWorld(player) || !(options.cash || options.drugs || options.important || options.boxes)) {
            reset();
            return;
        }
        const float distance=std::min(float(radius),maxDistance);
        if (now>=next) {
            sample(world,player,distance,options);
            next=now+interval;
        }
        const auto nativeEnd=frame.points.begin()+frame.count;
        for (unsigned i=0;i<count && frame.count<frameCapacity;++i) {
            const auto& m=points[i];
            if (loot::dist2(player,m.position)>distance*distance) continue;
            if (std::any_of(frame.points.begin(),nativeEnd,[&](const Marker& other) {
                return other.identity==m.identity;
            })) continue;
            frame.points[frame.count++]=m;
            ++stats.added;
        }
    }
};
} // namespace nativefocus
