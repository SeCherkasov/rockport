#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {
struct BodyAttachmentPlacementContext;

// Observed attachment prefix at body +0x14c; allocation and ownership are unknown.
struct __attribute__((may_alias)) BodyAttachmentPlacement {
    bool Place();
    static bool NFS_THISCALL PlaceEntry(void*);

    unsigned char unk_00[0x10];
    void* volatile target;
    unsigned char unk_14[8];
    volatile unsigned char enabled;
    unsigned char unk_1d[3];
    volatile float localOffset[3];
    volatile float pivot[3];
    volatile unsigned placementState;

private:
    void GatherBodyPose(BodyAttachmentPlacementContext&, void* heldTable);
    void RotateLocalOffset(BodyAttachmentPlacementContext&);
    bool PublishWorldPosition(BodyAttachmentPlacementContext&);
};
static_assert(offsetof(BodyAttachmentPlacement, target) == 0x10);
static_assert(offsetof(BodyAttachmentPlacement, enabled) == 0x1c);
static_assert(offsetof(BodyAttachmentPlacement, localOffset) == 0x20);
static_assert(offsetof(BodyAttachmentPlacement, pivot) == 0x2c);
static_assert(offsetof(BodyAttachmentPlacement, placementState) == 0x38);
static_assert(sizeof(BodyAttachmentPlacement) == 0x3c);
}  // namespace nfs::car
