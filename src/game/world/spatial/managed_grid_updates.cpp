#include "game/world/spatial/managed_grid_updates.h"
#include "game/world/collision/collision_grid_nodes.h"
#include "game/world/collision/world_connection_server.h"
#include "game/world/collision/world_connection_record.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::world {
void NFS_THISCALL Update_7847a0(void*);

namespace {
struct __attribute__((may_alias)) ElementLink {
    ElementLink* volatile next;
    unsigned char unknown04[4];
};
struct __attribute__((may_alias)) ConnectionSource {
    unsigned char unknown00[0x44];
    unsigned volatile id;
};
static_assert(sizeof(ElementLink) == 8);
static_assert(offsetof(ConnectionSource, id) == 0x44);

ElementLink* Head() {
    const volatile auto& nodes = CollisionGridNodes();
    return reinterpret_cast<ElementLink*>(nodes.head);
}
}  // namespace

void ManagedGridUpdates::UpdateAll() {
    ElementLink* const head = Head();
    ElementLink* element = head->next;
    if (element == head) return;
    do {
        // The update retains its native scratch-frame contract in its own TU.
        Update_7847a0(reinterpret_cast<unsigned char*>(element) + 8u);
        element = element->next;
    } while (element != Head());
}

int ManagedGridUpdates::RebuildConnection(void* source) {
    return RebuildArgument(source);
}

int ManagedGridUpdates::RebuildArgument(void* const& argument) {
    WorldConnectionServer* const acquireServer = WorldConnectionServer::Current();
    auto* const source = static_cast<ConnectionSource*>(
        static_cast<void* const volatile&>(argument));
    const unsigned acquireId = source->id;
    auto* const transform = static_cast<WorldConnectionRecord*>(
        acquireServer->Acquire(acquireId));
    using CopyTransform = void(void*, void*);
    CodeAt<CopyTransform>(0x0045e240u)(
        transform, reinterpret_cast<unsigned char*>(source) + 4u);

    WorldConnectionServer* const releaseServer = WorldConnectionServer::Current();
    transform->ClearCachedViews();
    const unsigned releaseId = source->id;
    releaseServer->Release(releaseId);
    return 0;
}

struct ManagedGridUpdateEntries {
    static int Rebuild(void* const& source) {
        return ManagedGridUpdates::RebuildArgument(source);
    }
};

void WGridManagedDynamicElem_UpdateElems() {
    ManagedGridUpdates::UpdateAll();
}
__attribute__((naked)) int Rebuild_784f70(void*) {
    // Keep Current() before reading the original caller's source argument.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 "call %P0\n\tlea 4(%%esp),%%esp\n\tret"
                 :: "i"(&ManagedGridUpdateEntries::Rebuild));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00784af0, nfs::world::WGridManagedDynamicElem_UpdateElems);
NFS_DIAGNOSTIC_CODE(0x00784af0, nfs::world::WGridManagedDynamicElem_UpdateElems);
NFS_BIND_CODE(0x00784f70, nfs::world::Rebuild_784f70);
NFS_DIAGNOSTIC_CODE(0x00784f70, nfs::world::Rebuild_784f70);
