#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"



// PickByMode, EA library unit 02.

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A2160, 46 bytes. Picks a float by the front-end mode (0x00516E20,
// thiscall on the manager 0x00516E10 answers): mode 2 reads 0x008B719C,
// modes 3 and 5 read 0x00890968, anything else 0x008B7180. The value is
// returned as loaded (fld, ret). cdecl, ret.
using Manager7a2160Fn = void*();
using Mode7a2160Fn = unsigned NFS_THISCALL(void* self);

float NFS_THISCALL PickByMode_7a2160(void* /*self*/) {
    FEManager* const manager = FEManager::Current();
    switch (manager->GarageType()) {
    case 2:
        return NFS_OBJ(rdata_008B719C, .field_00);
    case 3:
    case 5:
        return NFS_OBJ(sharedFloatZero);
    default:
        return NFS_OBJ(rdata_008B7180, .field_00);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a2160, nfs::frontend::PickByMode_7a2160);
NFS_DIAGNOSTIC_CODE(0x007a2160, nfs::frontend::PickByMode_7a2160);
