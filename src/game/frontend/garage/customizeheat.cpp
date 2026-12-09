#include <cstddef>

#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/garage/vehicle_heat_record.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The heat of the car being customised; the same lookup as MeterLevel in
// frontend/heatmeter.cpp.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0056F120, the career record by handle (frontend/recordat.cpp):
// thiscall, one stack word, the record or null.
using Record7a56f0Fn = void* NFS_THISCALL(void* table, unsigned handle);

// 0x007A56F0, 51 bytes. The reference map names it
// CarCustomizeManager::GetActualHeat. With the car at +0x4, its handle
// byte +0x11 is looked up in the career table (+0x414 of the +0x10 of the
// object whose address stands in 0x0091CF90); a found record's heat
// (0x0056F7B0, a tail jump) is the answer. Otherwise the float at
// 0x00890DA8 (-1.0) is. Thiscall, no stack words, bare `ret`.
float NFS_THISCALL GetActualHeat_7a56f0(void* self) {
    auto* const car_customize_manager = static_cast<::nfs::frontend::CarCustomizeManager*>(self);
    void* const car = car_customize_manager->field_4;
    if (car != nullptr) {
        void* const table = static_cast<unsigned char*>(
                                At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10)) +
                            0x414;
        void* const record = ::nfs::CodeAt<Record7a56f0Fn>(0x0056f120u)(
            table, At<unsigned char>(car, 0x11));
        if (record != nullptr) {
            return ::nfs::frontend::ReadVehicleHeat(record);
        }
    }
    return NFS_OBJ(earlySharedFloatNegativeOne);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a56f0, nfs::frontend::GetActualHeat_7a56f0);
NFS_DIAGNOSTIC_CODE(0x007a56f0, nfs::frontend::GetActualHeat_7a56f0);

namespace nfs::frontend {
namespace {
struct __attribute__((may_alias)) VehicleHeatRecord {
    unsigned char prefix[0x0c];
    float heat;
};
static_assert(offsetof(VehicleHeatRecord, heat) == 0x0c);
}  // namespace

float NFS_THISCALL ReadVehicleHeat(const void* record) {
    return static_cast<const VehicleHeatRecord*>(record)->heat;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056f7b0, nfs::frontend::ReadVehicleHeat);
NFS_DIAGNOSTIC_CODE(0x0056f7b0, nfs::frontend::ReadVehicleHeat);
