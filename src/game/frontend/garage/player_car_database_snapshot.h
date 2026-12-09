#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::attrib { struct UserProfile; }
namespace nfs::frontend {

// A borrowed prefix used by 57FC50/57FC90, not the enclosing allocation.
// The snapshot is consumed explicitly by the existing UI transitions.
struct PlayerCarDatabaseSnapshot {
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        BeginIfAbsent(PlayerCarDatabaseSnapshot* self);
    static bool NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        ConsumeDifference(PlayerCarDatabaseSnapshot* self);

    unsigned char unk_00[0x10];
    attrib::UserProfile* profile;
    unsigned char unk_14[0x110];
    void* snapshot;
};
static_assert(offsetof(PlayerCarDatabaseSnapshot, profile) == 0x10);
static_assert(offsetof(PlayerCarDatabaseSnapshot, snapshot) == 0x124);

}
