#pragma once

#include "core/original.h"

namespace nfs::world {

// State transitions of the shared world grid, instance packs and collider registry.
// This is a global protocol; it does not assert a WCollisionMgr object layout.
class CollisionWorldState final {
public:
    // Registration words use only the borrowed context's count +20 and slots +24.
    // No complete object layout or callback signature is asserted here.
    static void NFS_THISCALL AppendRegisteredWord(void* context, unsigned value);
    static void NFS_THISCALL RemoveRegisteredWord(void* context, const void* value);

    static void __attribute__((force_align_arg_pointer)) Shutdown();
    static void Restart();
    static void NFS_THISCALL Reset(void* instanceContext);

private:
    static void ReleaseWorld(void* world);
    static void ReleaseTreeHolder(void* holder);
    static void RestoreGridSnapshot();
    static void EmptyCollisionTree();
    static void RebuildGrid();
    static void FlagInstancePacks(void* instanceContext);
    static void ClearRegisteredColliders();
};

}  // namespace nfs::world
