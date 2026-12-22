#pragma once
#include <cstdint>
#include <cstddef>
namespace nativefocus {
constexpr uint32_t buildId=1794606036;
constexpr uintptr_t submitRva=0x1479730, managerRva=0x8766950;
constexpr unsigned char expected[]={
    0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0xc8,0x00,0x00,0x00
};
struct Check {unsigned rva,length,hash;};
constexpr Check checks[]={
    {0x1479730,545,0xca7f15da},
    {0x2800e50,1043,0xdebbb22f},
    {0x2801270,1012,0x5e5f4d12},
    {0x2802080,439,0x6be4d446},
    {0x2800b00,579,0xb2fc4170},
    {0x27fbfd0,406,0x2161ff26},
    {0x2813210,688,0xed23090a},
    {0x4e929d0,87,0x3bce57c6},
    {0x4dc3790,36,0xb8882da0}, // object +0x70, 32 m sectors
    {0xc51630,76,0x636124aa},
    {0x3c2cca0,57,0xf4936b95},
    {0x32a7910,961,0x30c067ca},
    {0x4f42690,71,0xc0f44b59},
    {0x14796c0,101,0x2adff98c},
    {0x53cdb00,48,0x79a06395},
    {0x36a52d0,57,0x2eab4cb1},
    {0x53cdb30,90,0x085ad0fa},
    {0x526e340,49,0x1a8f4758},
    {0x28008e0,534,0xcecd7959},
    {0x27fb960,53,0x859f48f4},
    {0x28070c0,226,0xfab86f8a},
    {0x28071b0,23,0x317c602f},
    {0x51d0d80,65,0x14c658da},
    {0x4372d0,361,0xb0af7678},
    // Optional short-range HUD query, result collector and Focus loot class.
    {0x2672220,168,0x721f8db4},
    {0x55b0830,38,0x2dbe2ba7},
    {0x51d0bc0,445,0x1938adff}
};
constexpr unsigned firstWallCheck=sizeof(checks)/sizeof(Check)-3;
constexpr auto objectsRva=checks[firstWallCheck].rva;
constexpr auto lootClassRva=checks[firstWallCheck+2].rva;
inline uint32_t fingerprint(const unsigned char* data,size_t size) {
    uint32_t f=2166136261u;
    for (size_t i=0;i<size;++i) f=(f^data[i])*16777619u;
    return f;
}
}
