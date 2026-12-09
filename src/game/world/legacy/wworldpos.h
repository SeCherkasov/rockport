#pragma once

#include "core/original.h"
#include "game/world/collision/instance_query.h"

#include <cstddef>

namespace nfs::world {

// 0x00449320: ECX is the block; one raw stack word is copied to +0x34.
// RET4, full EAX=self; no own FP or incoming word mutation. Size unknown.
void* NFS_THISCALL Construct_449320(void* self, unsigned raw_word);
using Construct_449320Fn = decltype(Construct_449320);

// 0x00779310: ECX is the result object; three stack pointers are the
// instance vector, segment start and segment end. RET12, AL=0 on both
// exits; upper EAX bits are not a result. The x87 stack is balanced.
#if defined(__i386__)
bool NFS_THISCALL FindClosestFace_779310(void* self, void* instances,
                                      const void* start, const void* end);
using FindClosestFace_779310Fn = decltype(FindClosestFace_779310);
#else
struct WWorldPos;
bool FindClosestFace_779310(WWorldPos& position,CollisionInstances instances,const void* start,const void* end);
using FindClosestFace_779310Fn=decltype(FindClosestFace_779310);
#endif

// WWorldPos, as its methods read it (constructor 0x00449320). The words
// at +0x30 overlay a DWORD state and the high WORD counter at +0x32.
// 779310 increments that counter, then updates found bit0 in the DWORD.
// The raw parameter word
// at +0x34 is also read by x87; use four-byte copies for that view.
// The size is not known here.
struct WWorldPos {
    float field_0;
    float field_4;
    float field_8;
    unsigned char pad_c[0x4];
    float field_10;
    float field_14;
    float field_18;
    unsigned char pad_1c[0x4];
    float field_20;
    float field_24;
    float field_28;
    unsigned char field_2c;
    unsigned char field_2d;
    unsigned char pad_2e[0x2];
    union {
        unsigned field_30_bits;
        struct {
            unsigned short field_30_low;
            unsigned short field_32;
        };
    };
    unsigned field_34_bits;
#if defined(__i386__)
    unsigned field_38;
#else
    const void* field_38;
#endif
};

static_assert(offsetof(WWorldPos, field_0) == 0x0);
static_assert(offsetof(WWorldPos, field_4) == 0x4);
static_assert(offsetof(WWorldPos, field_8) == 0x8);
static_assert(offsetof(WWorldPos, field_10) == 0x10);
static_assert(offsetof(WWorldPos, field_14) == 0x14);
static_assert(offsetof(WWorldPos, field_18) == 0x18);
static_assert(offsetof(WWorldPos, field_20) == 0x20);
static_assert(offsetof(WWorldPos, field_24) == 0x24);
static_assert(offsetof(WWorldPos, field_28) == 0x28);
static_assert(offsetof(WWorldPos, field_2c) == 0x2c);
static_assert(offsetof(WWorldPos, field_2d) == 0x2d);
static_assert(offsetof(WWorldPos, pad_2e) == 0x2e);
static_assert(offsetof(WWorldPos, field_30_bits) == 0x30);
static_assert(offsetof(WWorldPos, field_30_low) == 0x30);
static_assert(offsetof(WWorldPos, field_32) == 0x32);
static_assert(offsetof(WWorldPos, field_34_bits) == 0x34);
static_assert(offsetof(WWorldPos, field_38) == 0x38);

// Copy the word at every call site: callbacks can change it between probes.
inline float ReadWorldPos34(const WWorldPos* pos) {
    float value;
    __builtin_memcpy(&value, &pos->field_34_bits, sizeof value);
    return value;
}

}  // namespace nfs::world
