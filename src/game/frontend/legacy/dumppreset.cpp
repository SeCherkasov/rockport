#include "game/frontend/garage/state_storage.h"
#include "core/field.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/rideinfo.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Fill_56f2b0(void* self, void* sink);
}  // namespace nfs::frontend
namespace nfs::sweep19 {
void NFS_STDCALL RideInfo_DumpForPreset(unsigned);
}  // namespace nfs::sweep19



// DumpPreset, EA library unit 03.

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A7530, 69 bytes. Builds a 0x310-byte RideInfo on the frame from the
// render-record index of the object at 0x009B9EC4 (0x005816B0), fills it from the
// customisation record at 0x009B9EDC (0x0056F2B0) and dumps it for the
// preset (0x00748040). cdecl, ret.
using WriteRide7a7530Fn = void NFS_THISCALL(void* self, void* ride);
using DumpForPreset7a7530Fn = void NFS_STDCALL(unsigned owner);

void DumpPreset_7a7530() {
    alignas(4) unsigned char ride[0x310];
    void* const owner = NFS_OBJ(carCustomizationStorage, .manager.field_4);
    const unsigned record = ::nfs::frontend::FindCarRenderRecordIndex(owner);
    ::nfs::frontend::RideInfo::Initialize(
        reinterpret_cast<::nfs::frontend::RideInfo*>(ride),
        record, 0, 0, 0);
    ::nfs::Named<WriteRide7a7530Fn>(&::nfs::frontend::Fill_56f2b0)(
        &reinterpret_cast<::nfs::copy::Bss_009B9EC0*>(NFS_AT(carCustomizationStorage))->field_1C[0], ride);
    ::nfs::Named<DumpForPreset7a7530Fn>(&::nfs::sweep19::RideInfo_DumpForPreset)(
        reinterpret_cast<unsigned>(owner));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a7530, nfs::frontend::DumpPreset_7a7530);
NFS_DIAGNOSTIC_CODE(0x007a7530, nfs::frontend::DumpPreset_7a7530);
