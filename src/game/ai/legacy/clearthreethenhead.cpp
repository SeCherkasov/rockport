#include "core/fill.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "core/original_data/location.h"

// ClearThreeThenHead, zAI.obj.

namespace nfs::leaf {

// mov eax,ecx / three fields zeroed / mov [eax],V / ret
template <unsigned O1, unsigned O2, unsigned O3, auto V>
void* NFS_THISCALL ClearThreeThenHead(void* self) {
    static_assert(O1 == 4 && O2 == 8 && O3 == 12);
    auto* const vector = static_cast<::nfs::copy::Bss_WordVector16*>(self);
    vector->field_04 = nullptr;
    vector->field_08 = 0;
    vector->field_0C = 0;
    vector->vtable_00 = reinterpret_cast<void*>(V.Address());
    return self;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00430910, nfs::leaf::ClearThreeThenHead<0x4u, 0x8u, 0xcu, ::nfs::ai::dispatch::CopManagerAndVehicleStorage::Location<>()>);
NFS_DIAGNOSTIC_CODE(0x00430910, nfs::leaf::ClearThreeThenHead<0x4u, 0x8u, 0xcu, ::nfs::ai::dispatch::CopManagerAndVehicleStorage::Location<>()>);
