#pragma once

#include "core/original.h"
#include "game/math/transforms/transform.h"
#include <cstddef>

namespace nfs::car {
struct __attribute__((may_alias)) AttachmentTransform {
    unsigned char unk_00[0x10];
    math::Matrix4 matrix;
};
// A pooled source anchor: raw position words or a borrowed transform.
struct __attribute__((may_alias)) AttachmentSourceEntry {
    AttachmentSourceEntry* volatile next;
    volatile unsigned positionBits[3];
    AttachmentTransform* volatile transform;

    AttachmentSourceEntry* Initialize(unsigned x, unsigned y, unsigned z);
    static AttachmentSourceEntry* NFS_THISCALL ConstructEntry(
        AttachmentSourceEntry*, unsigned, unsigned, unsigned)
        __attribute__((naked, noipa));
private:
    static AttachmentSourceEntry* ConstructBorrowed(AttachmentSourceEntry*,
        const volatile unsigned*) __attribute__((noipa, force_align_arg_pointer));
};
struct __attribute__((may_alias)) AttachmentSourceRing {
    AttachmentSourceEntry* volatile next;
    unsigned unk_04;
};
struct __attribute__((may_alias)) EffectAnchorRing {
    AttachmentSourceEntry* volatile next;
    AttachmentSourceEntry* volatile previous;
};
struct __attribute__((may_alias)) AttachmentSourceOwner {
    unsigned char unk_00[0x150];
    void* volatile record;
};
// Existing borrowed source view from AttachIncoming. The primary/secondary
// partial rings are exactly anchor slots 10/9; they are not extra storage.
struct __attribute__((may_alias)) CarAttachmentSource {
    unsigned char unk_00[0x84];
    AttachmentSourceOwner* volatile owner;
    void* volatile attribute;
    unsigned char unk_8c[0xcc];
    volatile unsigned char anchorsSeeded;
    unsigned char unk_159[3];
    union {
        EffectAnchorRing anchors[28];
        struct {
            unsigned char unk_15c[0x48];
            AttachmentSourceRing secondary;
            AttachmentSourceRing primary;
        };
    };

    void SeedEffectAnchors(void* corners);
    static unsigned NFS_THISCALL SeedEffectAnchorsEntry(CarAttachmentSource*, void*)
        __attribute__((naked, noipa));
private:
    struct SeedFrame;
    static unsigned SeedIncoming(CarAttachmentSource*, SeedFrame*,
        const volatile unsigned*, unsigned) __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(AttachmentSourceEntry, positionBits) == 4);
static_assert(offsetof(AttachmentSourceEntry, transform) == 0x10);
static_assert(sizeof(AttachmentSourceEntry) == 0x14);
static_assert(sizeof(EffectAnchorRing) == 8);
static_assert(offsetof(CarAttachmentSource, owner) == 0x84);
static_assert(offsetof(CarAttachmentSource, attribute) == 0x88);
static_assert(offsetof(CarAttachmentSource, anchorsSeeded) == 0x158);
static_assert(offsetof(CarAttachmentSource, anchors) == 0x15c);
static_assert(offsetof(CarAttachmentSource, secondary) == 0x1a4);
static_assert(offsetof(CarAttachmentSource, primary) == 0x1ac);
} // namespace nfs::car
