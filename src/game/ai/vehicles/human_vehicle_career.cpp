#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/vehicles/human_vehicle_lifecycle_internal.h"
#include "game/frontend/garage/player_car_database_records.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56dbe0(void*, int);
void* NFS_THISCALL RecordAt_56ecf0(void*, int);
void* NFS_THISCALL RecordAt_56f120(void*, unsigned char);
}
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
struct SettingsPrefix {
    unsigned char unk_00[0x10];
    void* volatile career;
    unsigned char unk_14[0x118];
    volatile unsigned char flags;
};
struct OwnerPrefix { unsigned char unk_00[4]; void* volatile interfaces; };
struct SelectedCar { unsigned char unk_00[0x11]; volatile unsigned char careerIndex; };
struct ValueTable { unsigned unk_00; long double NFS_THISCALL (*value)(void*); };
static_assert(offsetof(SettingsPrefix, flags) == 0x12c);
static_assert(offsetof(OwnerPrefix, interfaces) == 4);
static_assert(offsetof(SelectedCar, careerIndex) == 0x11);
static_assert(offsetof(ValueTable, value) == 4);

unsigned SaveDrivingValue(long double wide) {
    float rounded;
    unsigned short status;
    // Native435073 FST publishes F32 but FCOMP consumes the unrounded ST0.
    // TEST AH,41 retains NaN/equal/below; ordered-above chooses exactly5.0f.
    asm volatile("fsts %[rounded]\n\tfcomps %[maximum]\n\tfnstsw %%ax"
        : [rounded] "=m"(rounded), "=a"(status)
        : [maximum] "m"(Global<const float>(NFS_AT(earlySharedFloatFive))), "t"(wide)
        : "cc", "memory", "st");
    return (status & 0x4100u) == 0 ? 0x40a00000u : __builtin_bit_cast(unsigned, rounded);
}
SettingsPrefix* Settings() {
    return Global<SettingsPrefix* volatile>(NFS_AT(bss_0091CF90));
}
}  // namespace

void AIVehicleHuman::SaveCareerDrivingValue(Lifetime& lifetime) {
    auto* const owner = static_cast<OwnerPrefix*>(base.base.base.base.field_34);
    void* interfaces = owner->interfaces;
    asm volatile("" : "+r"(interfaces) : : "memory");
    lifetime.credit = 1;
    asm volatile("" : : : "memory");
    void* const found = stl::SortedFindValue8(interfaces, CodeAddress(0x004037e0u));
    if (found == nullptr) return;
    const auto* const table = *static_cast<const ValueTable* const volatile*>(found);
    const unsigned value = SaveDrivingValue(table->value(found));
    frontend::RecordAt_56dbe0(Settings(), 0xb);
    SettingsPrefix* const settings = Settings();
    if ((settings->flags & 1u) == 0) return;
    void* const career = settings->career;
    // Both native LEAs are wrapped32 even for a non-null near-end address.
    auto* const index = reinterpret_cast<const volatile int*>(reinterpret_cast<unsigned>(career) + 0xa8u);
    if (index == nullptr) return;
    void* const database = reinterpret_cast<void*>(reinterpret_cast<unsigned>(career) + 0x414u);
    if (database == nullptr) return;
    auto* const car = static_cast<SelectedCar*>(frontend::RecordAt_56ecf0(database, *index));
    if (car == nullptr) return;
    auto* const record = static_cast<volatile frontend::PlayerCarCareerRow*>(
        frontend::RecordAt_56f120(database, car->careerIndex));
    if (record != nullptr) record->unk_0c = value;
}
}  // namespace nfs::ai
