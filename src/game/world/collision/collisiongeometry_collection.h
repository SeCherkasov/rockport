#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

struct CollisionNodeArguments;
struct CollisionRunArguments;

// CollisionGeometry::Collection, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct Collection {
    void* Root() const;
    void* FindPointCloud(const void* key) const;
    static void* NFS_THISCALL RootEntry(void* self);
    static void* NFS_THISCALL FindPointCloudEntry(void* self, const void* key);

    bool SubmitRun(CollisionRunArguments& original);
    static bool NFS_THISCALL SubmitRunEntry(
        void* self, void* bounds, void* record, void* fallback, unsigned expand);

    bool AddNode(CollisionNodeArguments& original);
    static bool NFS_THISCALL AddNodeEntry(
        void* self, void* bounds, void* node, void* fallback, unsigned expand);

    unsigned char pad_0[0x4];
    int field_4;
private:
    struct NodePlacement;
    struct RunSubmission;
};
static_assert(offsetof(Collection, field_4) == 0x4);

}  // namespace nfs::world
