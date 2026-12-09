#pragma once

#include <cstddef>
#include "game/math/transforms/transform.h"

namespace nfs::camera {

// Borrowed pose: position +20 and orientation +50 are the parts consumed
// by the mirror (0x00476690). Its surrounding vehicle data stays opaque.
struct __attribute__((may_alias)) MirrorCameraAnchor {
    unsigned char unk_00[0x20];
    float position[3];
    unsigned char unk_2c[0x24];
    math::Matrix4 orientation;
};

// Existing camera rig parameters published by this mover. The mover owns
// neither the rig nor the vehicle anchor.
struct __attribute__((may_alias)) MirrorCameraRig {
    unsigned char unk_00[0xbc];
    unsigned nearPlane;
    unsigned farPlane;
    unsigned short fieldOfView;
    unsigned char unk_c6[0x1ea];
    unsigned mirrorState;
};

struct __attribute__((may_alias)) RearViewMirrorCameraMover {
    unsigned table;
    unsigned char unk_04[0x0c];
    int shakeKind;
    unsigned char unk_14[8];
    MirrorCameraRig* rig;
    unsigned char unk_20[0x60];
    MirrorCameraAnchor* anchor;

    static RearViewMirrorCameraMover* Construct(
        RearViewMirrorCameraMover* self, unsigned recordIndex,
        const volatile unsigned& anchorWord);
    void Destroy();
    RearViewMirrorCameraMover* Delete(const volatile unsigned& flagsWord);
    MirrorCameraAnchor* Anchor() const;
    void UpdateFrameArguments(const volatile unsigned& stepWord);
};

static_assert(offsetof(MirrorCameraAnchor, position) == 0x20);
static_assert(offsetof(MirrorCameraAnchor, orientation) == 0x50);
static_assert(offsetof(MirrorCameraRig, nearPlane) == 0xbc);
static_assert(offsetof(MirrorCameraRig, farPlane) == 0xc0);
static_assert(offsetof(MirrorCameraRig, fieldOfView) == 0xc4);
static_assert(offsetof(MirrorCameraRig, mirrorState) == 0x2b0);
static_assert(offsetof(RearViewMirrorCameraMover, table) == 0);
static_assert(offsetof(RearViewMirrorCameraMover, shakeKind) == 0x10);
static_assert(offsetof(RearViewMirrorCameraMover, rig) == 0x1c);
static_assert(offsetof(RearViewMirrorCameraMover, anchor) == 0x80);
static_assert(sizeof(RearViewMirrorCameraMover) == 0x84);

}  // namespace nfs::camera
