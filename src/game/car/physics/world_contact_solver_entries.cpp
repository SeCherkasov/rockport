#include "game/car/physics/world_contact_solver.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::car {
bool NFS_THISCALL ResolveWorldContact(void* self, WorldContact* contact, int passes) {
    return WorldContactSolver(*static_cast<CollisionFrame*>(self))
        .ResolveArguments(contact, passes);
}
}
#if defined(__i386__)
NFS_BIND_CODE(0x00488830, nfs::car::ResolveWorldContact);
NFS_DIAGNOSTIC_CODE(0x00488830, nfs::car::ResolveWorldContact);

#endif
