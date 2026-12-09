#pragma once

#include <cstddef>

#include "core/original.h"

namespace nfs::world {

// WCollisionPack, as its methods read it. Offsets
// written with two types stay At<> in the bodies and are not fields here.
// Construction/deletion at 772D70/772CB0 prove the 0x18-byte storage extent.
struct WCollisionPack {
    unsigned field_0;
    unsigned field_4;
    void* field_8;
    unsigned field_c;
    void* field_10;
    unsigned field_14;

    // Original S+4 is borrowed: construction reads after reset stores;
    // deletion samples only its low byte before the different reset order.
    static WCollisionPack* NFS_THISCALL ConstructStorage(void* self, int size);
    static WCollisionPack* NFS_THISCALL DeleteStorage(void* self, unsigned flags);

    // 7639B0: held ECX pack, original S+4 chunk/offset scratch and S+8
    // relocation, RET8. Publishes section views, then resolves article slots.
    static void NFS_THISCALL ResolveSections(void* self, void* chunk,
                                             unsigned relocation);

    // 76C780: holds ECX, ignores its physical S+4 word, RET4. Publishes
    // the loaded group's key, relocates its contents and resolves articles.
    static void NFS_THISCALL BindLoadedGroup(void* self, int unread);

    // 76C6A0: stdcall1, original S+4 held pack, RET4; ECX is unused.
    // Propagates each instance's flags to its eligible shape and faces.
    static void NFS_STDCALL FlagInstanceSurfaces(void* pack);

private:
    struct StorageLifetime;
    struct InstanceFlags;
    struct LoadedGroupBinding;
    struct SectionResolution;
    static void ResolveBorrowed(void* owner, void* arguments);
};

static_assert(offsetof(WCollisionPack, field_0) == 0x0);
static_assert(offsetof(WCollisionPack, field_14) == 0x14);
static_assert(sizeof(WCollisionPack) == 0x18);
static_assert(offsetof(WCollisionPack, field_4) == 0x4);
static_assert(offsetof(WCollisionPack, field_8) == 0x8);
static_assert(offsetof(WCollisionPack, field_c) == 0xc);
static_assert(offsetof(WCollisionPack, field_10) == 0x10);

}  // namespace nfs::world
