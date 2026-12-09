#pragma once

#include <cstddef>

namespace nfs::world {

// ParameterMapsManager, as its methods read it. Offsets
// written with two types stay At<> in the bodies and are not fields here.
// The size is not known here.
struct ParameterMapsManager {
    void* field_0;
};

static_assert(offsetof(ParameterMapsManager, field_0) == 0x0);

void ReleaseParameterMapRegistry();

}  // namespace nfs::world
