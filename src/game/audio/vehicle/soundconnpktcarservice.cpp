#include "game/memory/scalar_deleting_storage.h"
#include "game/array/element_lifetime.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/soundconn_pkt_car_service.h"
#include "game/sim/packet_dispatch.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// SoundConn::Pkt_Car_Service, zEAXSound.obj.

namespace nfs::audio {
namespace {

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x004AE660, 77 bytes. Destructor: the four 0x14-byte elements at +0x44
// are destroyed by __ehvec_dtor (0x007C8F50, stdcall `ret 0x10`: block,
// element size, count, destructor 0x004690B0), then the base vtable
// 0x008967E4 is stored. Thiscall, bare `ret`.
using VectorDtorFn = void NFS_STDCALL(void* block, unsigned size,
                                      unsigned count, decltype(&::nfs::attrib::HandleRelease) destructor);
void NFS_THISCALL Destroy_4ae660(void* self) {
    auto* const soundConnPktCarService = static_cast<::nfs::audio::SoundConn_Pkt_Car_Service*>(self);
    ::nfs::array::DestroyElements(Field(self, 0x44), 0x14u, 4u,
                                             reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(&::nfs::attrib::HandleRelease));
    ::nfs::sim::PacketDispatch::RestoreBaseTable(soundConnPktCarService->field_0);
}


}  // namespace nfs::audio

NFS_BIND_CODE(0x004ae660, nfs::audio::Destroy_4ae660);
NFS_DIAGNOSTIC_CODE(0x004ae660, nfs::audio::Destroy_4ae660);


NFS_BIND_CODE(0x004b8bb0,
    nfs::memory::DeleteOwnedStorage<0x004b8bb0, &nfs::audio::Destroy_4ae660>);
NFS_DIAGNOSTIC_CODE(0x004b8bb0,
    nfs::memory::DeleteOwnedStorage<0x004b8bb0, &nfs::audio::Destroy_4ae660>);
