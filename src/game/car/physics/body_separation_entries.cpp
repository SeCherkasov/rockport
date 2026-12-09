#include "game/car/physics/body_separation.h"
#include "game/car/physics/rigidbody.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::car {
bool SeparateBodies(void* first, unsigned char firstFixed, void* second,
                    unsigned char secondFixed, const float* direction,
                    float* correction, float magnitude, unsigned char pickFirst) {
    return BodySeparation(*static_cast<RigidBody*>(first)).ApplyArguments(
        firstFixed, *static_cast<RigidBody*>(second), secondFixed, direction,
        correction, magnitude, pickFirst);
}
}
#if defined(__i386__)
NFS_BIND_CODE(0x00698360, nfs::car::SeparateBodies);
NFS_DIAGNOSTIC_CODE(0x00698360, nfs::car::SeparateBodies);
#endif
