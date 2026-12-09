#include "core/field.h"
#include "game/world/render/view_listener_registry.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/vehicles/vehiclerenderconn.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
}  // namespace nfs
namespace nfs::world {
}  // namespace nfs::world



// VehicleRenderConn, zWorld.obj.


namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace


}  // namespace nfs::world

namespace nfs::world {
// 0x00744D80, 56 bytes. VehicleRenderConn::FetchData: hands the argument
// to slot +0x10 (thiscall, one word) of every connection in the vector
// whose begin sits at 0x009B37CC and count at 0x009B37D4 (the end
// re-read after each call). Cdecl, bare `ret`.
using Fetch744d80Fn = void NFS_THISCALL(void* connection, void* data);

void FetchData_744d80(void* data) {
    const auto& listeners = ::nfs::world::RenderViewListeners();
    void** it = listeners.Entries();
    if (it == listeners.Entries() + listeners.Count()) {
        return;
    }
    do {
        void* const connection = *it;
        Slot<Fetch744d80Fn>(connection, 0x10)(connection, data);
        ++it;
    } while (it !=
             listeners.Entries() + listeners.Count());
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00744d80, nfs::world::FetchData_744d80);
NFS_DIAGNOSTIC_CODE(0x00744d80, nfs::world::FetchData_744d80);
