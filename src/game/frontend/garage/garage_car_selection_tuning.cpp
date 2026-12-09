#include "game/frontend/garage/garage_car_selection_detail.h"
#include "game/frontend/widgets/slider_control.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/player_car_database_records.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"

namespace nfs::attrib { bool BlendJunkmanTuning_67c570(void*, float*); }
namespace nfs::frontend {
bool NFS_THISCALL Test_56f210(void*, void*);
namespace {

// The lower operand stays extended through the upper comparison. Copy the
// upper bound as an integer word, preserving native FCOM32/load/rounding order.
void StorePerformanceTarget(TwoStageSlider* meter, const volatile unsigned* share) {
    auto* const fields = static_cast<volatile TwoStageSlider*>(meter);
    unsigned upperBits;
    asm volatile(
        "flds %[low]\n\tflds %[share]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\tjne 1f\n\tfstp %%st(0)\n\tflds %[share]\n\t"
        "1: movl %[high], %%edx\n\tmovl %%edx, %[upper]\n\t"
        "fcoms %[upper]\n\tfnstsw %%ax\n\ttestb $0x05, %%ah\n\tjnp 2f\n\t"
        "fstp %%st(0)\n\tflds %[upper]\n\t2: fstps %[target]"
        : [upper] "=m"(upperBits), [target] "=m"(fields->secondaryValue)
        : [low] "m"(fields->control.lower), [share] "m"(*share),
          [high] "m"(fields->control.upperWord)
        : "eax", "edx", "st", "st(1)", "cc", "memory");
}
}

struct GarageCarSelectionScreen::PerformanceUpdate {
    FEPlayerCarDB* initialTable;
    PlayerCarRecord* record;
    attrib::CollectionHandle handle;
    volatile unsigned shares[3];
    volatile bool active = false;
};

void NFS_THISCALL GarageCarSelectionScreen::ClampPerformanceBits(TwoStageSlider*, unsigned) {
    // Initial native argument is a word push, without floating evaluation.
    asm volatile("jmp %P0" :: "i"(&SliderControl::SetValueStorage) : "memory");
}
void GarageCarSelectionScreen::PublishPerformanceMeter(
        TwoStageSlider* meter, const volatile unsigned* share) {
    ClampPerformanceBits(meter, *share);
    StorePerformanceTarget(meter, share);  // Fresh read after clamp callback.
    static_cast<volatile TwoStageSlider*>(meter)->Dispatch().control.updateGeometry(meter);
}

void GarageCarSelectionScreen::ReleasePerformanceHandle(void* payload) {
    auto& update = *static_cast<PerformanceUpdate*>(payload);
    if (!update.active) return;
    update.active = false;
    attrib::HandleRelease(&update.handle);
}
void GarageCarSelectionScreen::BlendSelectedPerformance(void* payload) {
    auto& update = *static_cast<PerformanceUpdate*>(payload);
    const unsigned collection = static_cast<volatile PlayerCarRecord*>(update.record)->unk_08;
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(&update.handle, collection);
    const unsigned char wideIndex =
        static_cast<volatile PlayerCarRecord*>(update.record)->wideIndex;
    update.active = true;  // Native state0 follows the late BYTE index read.
    if (wideIndex != 0xff) {
        // The bind callback may replace the profile. Native reacquires it here.
        auto* const currentTable = reinterpret_cast<FEPlayerCarDB*>(garage_car_detail::CarTable());
        auto* const customization = FEPlayerCarDB::WideRowByIndex(currentTable, wideIndex);
        Test_56f210(customization, &update.handle);
    }
    attrib::BlendJunkmanTuning_67c570(&update.handle,
        reinterpret_cast<float*>(const_cast<unsigned*>(update.shares)));
    update.active = false;
    attrib::HandleRelease(&update.handle);
}

void NFS_THISCALL GarageCarSelectionScreen::PublishPerformance(GarageCarSelectionScreen* screen) {
    const unsigned key = garage_car_detail::Highlighted(screen);
    if (key == 0xffffffffu) return;
    PerformanceUpdate update;
    update.initialTable = reinterpret_cast<FEPlayerCarDB*>(garage_car_detail::CarTable());
    update.record = FEPlayerCarDB::LookupRecord(update.initialTable, key);
    update.shares[0] = 0;
    update.shares[1] = 0;
    update.shares[2] = 0;
    if (update.record != nullptr)
        platform::RunWithRuntimeCleanup(BlendSelectedPerformance, ReleasePerformanceHandle, &update);
    // A missing record publishes zeros. A present handle is already released;
    // meter callbacks never inherit its cleanup credit.
    PublishPerformanceMeter(&screen->acceleration, &update.shares[2]);
    PublishPerformanceMeter(&screen->topSpeed, &update.shares[0]);
    PublishPerformanceMeter(&screen->handling, &update.shares[1]);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007b34c0, nfs::frontend::GarageCarSelectionScreen::PublishPerformance);
NFS_DIAGNOSTIC_CODE(0x007b34c0, nfs::frontend::GarageCarSelectionScreen::PublishPerformance);
