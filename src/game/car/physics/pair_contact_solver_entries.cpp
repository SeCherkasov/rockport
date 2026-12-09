#include "game/car/physics/pair_contact_solver.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::math {
unsigned char NFS_THISCALL ResolveContact_488f70(
    void* first, void* other, void* contact, int passes) {
    return car::PairContactSolver(*static_cast<car::CollisionFrame*>(first))
        .ResolveArguments(other, contact, passes);
}
}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x00488f70, nfs::math::ResolveContact_488f70);
NFS_DIAGNOSTIC_CODE(0x00488f70, nfs::math::ResolveContact_488f70);

#endif
