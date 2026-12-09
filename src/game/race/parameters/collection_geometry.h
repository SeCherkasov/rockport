#pragma once

#include "game/attrib/instances/attrib.h"

namespace nfs::race {

// Geometry attributes read through a borrowed collection handle.
class CollectionGeometry {
public:
    static void* RemapPosition(attrib::CollectionHandle& handle, void* out);
    static void HeadingFromRotationEncoded(attrib::CollectionHandle& handle,
                                           void* out, unsigned biasBits);
};

}  // namespace nfs::race
