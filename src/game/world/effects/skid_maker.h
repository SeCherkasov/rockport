#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// SkidMaker, as its methods read it. Offsets are from the bodies at
// 0x007267A0, 0x0072F120; the size is not known (no constructor read).
struct SkidMaker {
    static void NFS_THISCALL MakeSkid(SkidMaker* self, int check,
        const float* where, const float* other, int kind, float intensity);

    // Detach both ends and return the originally held set pointer.
    static void* NFS_THISCALL StopSkid(void* storage);

    void* field_0;

private:
    void ContinueInNewSet(const float* where, const float* other, int kind,
                          const float& intensity);
};

static_assert(offsetof(SkidMaker, field_0) == 0x0);

}  // namespace nfs::world
