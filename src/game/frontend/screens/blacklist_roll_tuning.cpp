#include "game/frontend/screens/blacklist_roll_screen.h"
#include "game/frontend/widgets/slider_control.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/player_car_database_records.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { bool BlendJunkmanTuning_67c570(void*, float*); }
namespace nfs::frontend {
bool NFS_THISCALL Test_56f210(void*, void*);
namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
using RedrawFn = void NFS_THISCALL(void*);

// Keep the native x87 operation/rounding order. In particular the low value
// stays extended until the non-popping high comparison, and the high bound
// travels through an integer word rather than an extra floating conversion.
void StoreClampedTarget(BlacklistRollScreen::Slider* meter,
                        const volatile unsigned* share) {
    unsigned upperBits;
    asm volatile(
        "flds %[low]\n\tflds %[share]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\tjne 1f\n\tfstp %%st(0)\n\tflds %[share]\n\t"
        "1: movl %[high], %%edx\n\tmovl %%edx, %[upper]\n\t"
        "fcoms %[upper]\n\tfnstsw %%ax\n\ttestb $0x05, %%ah\n\tjnp 2f\n\t"
        "fstp %%st(0)\n\tflds %[upper]\n\t2: fstps %[target]"
        : [upper] "=m"(upperBits), [target] "=m"(Field<float>(meter, 0x40))
        : [low] "m"(Field<float>(meter, 0x20)), [share] "m"(*share),
          [high] "m"(Field<unsigned>(meter, 0x1c))
        : "eax", "edx", "st", "st(1)", "cc", "memory");
}
}

struct BlacklistRollScreen::TuningUpdate {
    BlacklistRollScreen* screen;
    FEPlayerCarDB* table;
    PlayerCarRecord* record;
    attrib::CollectionHandle handle;
    volatile unsigned shares[3];
    volatile bool active = false;
};

void NFS_THISCALL BlacklistRollScreen::ClampTuningBits(Slider*, unsigned) {
    // Native pushes a share word, without evaluating it as a floating value.
    // The owner canonical entry keeps the same raw-word packet/RET4.
    asm volatile("jmp %P0" :: "i"(&SliderControl::SetValueStorage) : "memory");
}
void BlacklistRollScreen::PublishTuningMeter(Slider* meter, const volatile unsigned* share) {
    ClampTuningBits(meter, *share);
    // Clamp may mutate the retained output buffer. Native reads it again now.
    StoreClampedTarget(meter, share);
    const unsigned table = Field<unsigned>(meter, 0);
    auto* const redraw = reinterpret_cast<RedrawFn*>(
        Field<unsigned>(reinterpret_cast<void*>(table), 0x24));
    redraw(meter);
}

void BlacklistRollScreen::ReleaseTuningHandle(void* payload) {
    auto& update = *static_cast<TuningUpdate*>(payload);
    if (!update.active) return;
    update.active = false;
    attrib::HandleRelease(&update.handle);
}
void BlacklistRollScreen::PublishBoundTuning(void* payload) {
    auto& update = *static_cast<TuningUpdate*>(payload);
    const unsigned vehicleKey = static_cast<volatile PlayerCarRecord*>(update.record)->unk_08;
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(&update.handle, vehicleKey);
    const unsigned char wideIndex =
        static_cast<volatile PlayerCarRecord*>(update.record)->wideIndex;
    // Own native state0 is armed after this late index read, before the test.
    update.active = true;
    if (wideIndex != 0xff) {
        auto* const customization = FEPlayerCarDB::WideRowByIndex(update.table, wideIndex);
        Test_56f210(customization, &update.handle);
    }
    attrib::BlendJunkmanTuning_67c570(&update.handle,
        reinterpret_cast<float*>(const_cast<unsigned*>(update.shares)));
    PublishTuningMeter(&update.screen->sliders[0], &update.shares[2]);
    PublishTuningMeter(&update.screen->sliders[1], &update.shares[0]);
    PublishTuningMeter(&update.screen->sliders[2], &update.shares[1]);
    update.active = false;
    attrib::HandleRelease(&update.handle);
}

void NFS_THISCALL BlacklistRollScreen::PublishRivalPerformance(BlacklistRollScreen* screen) {
    TuningUpdate update;
    update.screen = screen;
    void* const holder = *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091CF90));
    Node* const rival = screen->currentRival;
    update.shares[0] = 0;
    update.shares[1] = 0;
    update.shares[2] = 0;
    auto* const profile = Field<unsigned char*>(holder, 0x10);
    const unsigned key = rival->key;
    update.table = reinterpret_cast<FEPlayerCarDB*>(profile + 0x414);
    update.record = FEPlayerCarDB::LookupRecord(update.table, key);
    platform::RunWithRuntimeCleanup(PublishBoundTuning, ReleaseTuningHandle, &update);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aa4b0, nfs::frontend::BlacklistRollScreen::PublishRivalPerformance);
NFS_DIAGNOSTIC_CODE(0x007aa4b0, nfs::frontend::BlacklistRollScreen::PublishRivalPerformance);
