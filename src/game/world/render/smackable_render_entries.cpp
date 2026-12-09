#include "game/world/render/smackable_render_connection.h"
#include "game/memory/pools/fast_mem_object_lifetime.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
void SmackableRenderConnection::FetchData(unsigned) {
    const unsigned head = NFS_AT(bss_009B2A10);
    auto* link = *reinterpret_cast<SmackableRenderLink* volatile*>(head);
    unsigned owner = link != nullptr ? reinterpret_cast<unsigned>(link) - 0x10u : 0u;
    const unsigned sentinel = head - 0x10u;
    while (owner != sentinel) {
        auto* const connection = reinterpret_cast<SmackableRenderConnection*>(owner);
        connection->Update();
        link = connection->link.next;
        owner = link != nullptr ? reinterpret_cast<unsigned>(link) - 0x10u : 0u;
    }
}
void* NFS_THISCALL Construct_742170(void* self, void* seed) {
    return SmackableRenderConnection::Initialize(self, seed);
}
void NFS_THISCALL Destroy_759080(void* self) {
    static_cast<SmackableRenderConnection*>(self)->Destroy();
}
void NFS_THISCALL Update_75abd0(void* self, unsigned) {
    static_cast<SmackableRenderConnection*>(self)->Update();
}
void Service_75adb0(unsigned stepBits) { SmackableRenderConnection::FetchData(stepBits); }
}  // namespace nfs::world
NFS_BIND_CODE(0x00742170, nfs::world::Construct_742170);
NFS_DIAGNOSTIC_CODE(0x00742170, nfs::world::Construct_742170);
NFS_BIND_CODE(0x00759080, nfs::world::Destroy_759080);
NFS_DIAGNOSTIC_CODE(0x00759080, nfs::world::Destroy_759080);
NFS_BIND_CODE(0x0075abd0, nfs::world::Update_75abd0);
NFS_DIAGNOSTIC_CODE(0x0075abd0, nfs::world::Update_75abd0);
NFS_BIND_CODE(0x0075adb0, nfs::world::Service_75adb0);
NFS_DIAGNOSTIC_CODE(0x0075adb0, nfs::world::Service_75adb0);
NFS_BIND_CODE(0x0075aba0, nfs::memory::FastMemObjectLifetime<nfs::world::SmackableRenderConnection>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0075aba0, nfs::memory::FastMemObjectLifetime<nfs::world::SmackableRenderConnection>::DeleteEntry);
