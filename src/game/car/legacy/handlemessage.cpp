#include "game/sim/world.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
void NFS_THISCALL Publish_67bf80(void* self);
}  // namespace nfs::car



// HandleMessage, zPhysics.obj.

namespace nfs::car {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0067C040, 53 bytes. Message handler: answers 0 unless the message id
// is 0x34027; then, when the word at 0x00925860 is zero and Sim::Exists
// (0x006E8D10, cdecl, `test al,al`) answers true, publishes the payload
// aligned up to 16 bytes from +0x7 (0x0067BF80, thiscall) and answers 1.
// Cdecl, bare `ret`.
using Handle67c040PublishFn = void NFS_THISCALL(void* payload);

unsigned HandleMessage_67c040(unsigned* message) {
    if (message[0] != 0x34027u) {
        return 0;
    }
    if (NFS_OBJ(bss_00925860) == 0 &&
        ::nfs::sim::SimulationWorld::Exists()) {
        const unsigned aligned =
            (reinterpret_cast<unsigned>(message) + 0x17u) & 0xfffffff0u;
        ::nfs::Named<Handle67c040PublishFn>(&::nfs::car::Publish_67bf80)(
            reinterpret_cast<void*>(aligned));
    }
    return 1;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067c040, nfs::car::HandleMessage_67c040);
NFS_DIAGNOSTIC_CODE(0x0067c040, nfs::car::HandleMessage_67c040);
