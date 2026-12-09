#include "game/car/parts/car_part_texture_names.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupEbb03e66_74d070(const void* self);
}

namespace nfs::frontend {
namespace {

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// Fills the part-enabled grid and clears the caliper flag when the current
// part is the native caliper kind or has the CALIPER name hash.
void NFS_THISCALL RideInfo::UpdatePartsEnabled(RideInfo* self) {
    auto* const obj = self;
    At<unsigned>(self, 0x274) = 0x01010101u;
    obj->field_278 = 0x01010101u;
    obj->field_27c = 0x01010101u;
    obj->field_280 = 0x01010101u;
    obj->field_284 = 0x01010101u;
    obj->field_288 = 0x01010101u;
    obj->field_28c = 0x01010101u;
    obj->field_290 = 0x01010101u;
    obj->field_294 = 0x01010101u;
    obj->field_298 = 0x01010101u;
    obj->field_29c = 0x01010101u;
    obj->field_2a0 = 0x01010101u;
    obj->field_2a4 = 0x01010101u;
    obj->field_2a8 = 0x01010101u;
    obj->field_2ac = 0x01010101u;
    obj->field_2b0 = 0x01010101u;
    At<unsigned>(self, 0x2b4) = 0x01010101u;
    obj->field_2b8 = 0x01010101u;
    obj->field_2bc = 0x01010101u;
    obj->field_2c0 = 0x01010101u;
    obj->field_2c4 = 0x01010101u;
    obj->field_2c8 = 0x01010101u;
    obj->field_2cc = 0x01010101u;
    obj->field_2d0 = 0x01010101u;
    obj->field_2d4 = 0x01010101u;
    obj->field_2d8 = 0x01010101u;
    obj->field_2dc = 0x01010101u;
    obj->field_2e0 = 0x01010101u;
    obj->field_2e4 = 0x01010101u;
    obj->field_2e8 = 0x01010101u;
    obj->field_2ec = 0x01010101u;
    obj->field_2f0 = 0x01010101u;
    obj->field_2f4 = 0x01010101u;
    obj->field_2f8 = 0x01010101u;
    obj->field_2fc = 0x0101u;
    obj->field_2fe = 0x01u;
    const unsigned caliper =
        ::nfs::str::Hash(Text(NFS_AT(brakeCaliperPartName)));
    void* const part = At<void*>(self, 0x300);
    bool named = false;
    if (part != nullptr && At<unsigned char>(part, 0x4) == 0x4cu) {
        if (reinterpret_cast<unsigned>(
                ::nfs::frontend::LookupEbb03e66_74d070(part)) == caliper) {
            named = true;
        }
    }
    if (part != nullptr &&
        (At<unsigned char>(part, 0x4) == 0x42u || named)) {
        obj->field_2b6 = 0u;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007517d0, nfs::frontend::RideInfo::UpdatePartsEnabled);
NFS_DIAGNOSTIC_CODE(0x007517d0, nfs::frontend::RideInfo::UpdatePartsEnabled);
