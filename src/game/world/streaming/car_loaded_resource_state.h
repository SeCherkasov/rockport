#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// Borrowed runtime prefixes read by 0x73A760/0x73A2A0. These do not establish
// allocation sizes; the existing owners continue to manage all resources.
struct __attribute__((may_alias)) CarLoadedSolidState {
    unsigned char unk_00[0x18];
    volatile unsigned state;
};
struct __attribute__((may_alias)) CarLoadedWheelState {
    unsigned char unk_00[8];
    volatile unsigned state;
};
struct __attribute__((may_alias)) CarLoadedSkinState {
    unsigned char unk_00[0xc];
    volatile unsigned char permanentState;
    volatile unsigned char temporaryState;
    volatile unsigned char compositeReady;
};
struct __attribute__((may_alias)) CarLoadedResourceLinks {
    unsigned char unk_00[0x348];
    CarLoadedSolidState* volatile solid;
    CarLoadedWheelState* volatile wheels;
    CarLoadedSkinState* volatile skin;
};
static_assert(offsetof(CarLoadedSolidState, state) == 0x18);
static_assert(offsetof(CarLoadedWheelState, state) == 8);
static_assert(offsetof(CarLoadedSkinState, permanentState) == 0xc);
static_assert(offsetof(CarLoadedSkinState, temporaryState) == 0xd);
static_assert(offsetof(CarLoadedSkinState, compositeReady) == 0xe);
static_assert(offsetof(CarLoadedResourceLinks, solid) == 0x348);
static_assert(offsetof(CarLoadedResourceLinks, wheels) == 0x34c);
static_assert(offsetof(CarLoadedResourceLinks, skin) == 0x350);

class CarLoadedResourceState final {
public:
    static int NFS_THISCALL SkinIsComplete(const CarLoadedSkinState* skin);
    // Native ignores incoming ECX and reads the record at original S+4.
    static int NFS_STDCALL IsComplete(const CarLoadedResourceLinks* resources);
};

}  // namespace nfs::world
