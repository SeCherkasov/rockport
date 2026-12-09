#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::camera {

// Raw coordinates are copied by MOV, including NaN payloads, before the
// look-at provider interprets them as floats.
struct LookAtPointWords {
    volatile unsigned x, y, z;
};

// Native table 894F28: ctor477540, update4775C0, dtor4775B0,
// scalar47AFD0. Only the proven prefix through the lens word is described.
struct __attribute__((may_alias)) LookAtCameraMover {
    volatile unsigned table;
    unsigned char unk_04[0x18];
    void* volatile renderer;
    unsigned char unk_20[0x60];
    LookAtPointWords eye;
    unsigned char unk_8c[4];
    LookAtPointWords aim;
    unsigned char unk_9c[4];
    LookAtPointWords up;
    unsigned char unk_ac[4];
    volatile unsigned short lens;

    LookAtCameraMover* Construct(unsigned recordIndex);
    void Destroy();
    static LookAtCameraMover* DeleteArgument(LookAtCameraMover*,
        const volatile unsigned& actualFlags);
    void UpdateArgument(const volatile unsigned& actualStep);

private:
    struct Pose;
    void CapturePose(Pose&) const;
};

static_assert(offsetof(LookAtCameraMover, renderer) == 0x1c);
static_assert(offsetof(LookAtCameraMover, eye) == 0x80);
static_assert(offsetof(LookAtCameraMover, aim) == 0x90);
static_assert(offsetof(LookAtCameraMover, up) == 0xa0);
static_assert(offsetof(LookAtCameraMover, lens) == 0xb0);

}  // namespace nfs::camera
