#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iterator>
#include "types.h"

namespace loot {
enum class Kind { None, Cash, Safe, Lockbox, Drug, Clue, Treasure, Jewels, Collection, RareWeapon, Important };
enum Group { Money, Boxes, Drugs, Valuables };
struct Style { Group group; const char* name; uint32_t color; };
constexpr uint32_t mint = 0x63F2A8FF, gold = 0xFFD06AFF, violet = 0xDEA4FFFF, sky = 0x75DFFFFF;
constexpr Style styles[] = {
    {Valuables, "", 0}, {Money,"现金",mint}, {Boxes,"保险箱",gold}, {Boxes,"锁箱",gold},
    {Drugs,"药物",violet}, {Valuables,"线索",sky}, {Valuables,"宝藏",sky},
    {Valuables,"珠宝",sky}, {Valuables,"收藏品",sky}, {Valuables,"珍稀武器",sky},
    {Valuables,"重要物品",sky}
};
inline const Style& style(Kind k) { return styles[static_cast<unsigned>(k)]; }

struct Model { uint64_t key; Kind kind; bool extra; bool priced; };
constexpr Model models[] = {
#include "Models.inc"
};
inline const Model* lookup(uint64_t key) {
    const auto end = std::end(models);
    auto i = std::lower_bound(std::begin(models), end, key,
                             [](const Model& m, uint64_t k){ return m.key < k; });
    return i != end && i->key == key ? i : nullptr;
}

inline bool validPos(Vector3 p) {
    return std::abs(p.x) < 100000.f && std::abs(p.y) < 100000.f && std::abs(p.z) < 100000.f;
}
inline float dist2(Vector3 a, Vector3 b) {
    float x=a.x-b.x, y=a.y-b.y, z=a.z-b.z;
    return x*x+y*y+z*z;
}
} // namespace loot
