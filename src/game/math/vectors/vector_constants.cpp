#include "game/math/vectors/vector_constants.h"

namespace nfs::math {

// Several engine paths consume whole vectors or quaternions from this block.
constinit const VectorConstants vectorConstants = {
    {}, {}, {0, 0, 0, 0x3f800000u}, 0x3f800000u, {},
    0x3f800000u, {}, 0x3f800000u, {},
};

} // namespace nfs::math
