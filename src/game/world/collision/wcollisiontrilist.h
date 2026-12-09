#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// The word-vector header at +4/+8/+C and current record-list slot at +10
// are the known storage view. The full object size remains unproven.
struct WCollisionTriList {
    unsigned char pad_0[0x10];
    void* field_10;

    // 782970: ECX owner, RET0. Clears records, then releases its word vector;
    // its one exceptional storage credit is distinct from normal teardown.
    static void NFS_THISCALL Destroy(void* self);

    // 787350: ECX owner, genuine S+4 triangle, RET4. May open/register a
    // 24-byte record list; the triangle home is read after those callbacks.
    static void NFS_THISCALL AddTriangle(void* self, void* triangle);

private:
    struct TriangleAddition;
    struct Destruction;
    static void AddBorrowed(void* owner, void* original);
};

static_assert(offsetof(WCollisionTriList, field_10) == 0x10);

void NFS_THISCALL ReleaseCollisionTriangleArray(void* storage);

}  // namespace nfs::world
