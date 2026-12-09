#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/original.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/audio/vehicle/shift_sound_fields.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib

// SFXCTL_Shifting, zEAXSound.obj.

// 0x004BBC10 -- thiscall, no stack arguments, bare `ret`.
//
// The body arms the object: it clears a run of fields, refuses outright when
// the number at the record's +0x2C is below 3000, and otherwise fills in the
// working state from the attribute table.
//
// Four attribute keys are asked of the record at +0x34: 0xF040E6B0 for a block
// that 0x004B3860 reads, 0xF2D90101 twice for a pair of words, and 0xCB89B8C8
// for one more. Every lookup falls back on 0x006269B0 with the width the
// original names -- 0x40 for the block, 4 for the words. Which of the two
// shapes the 0xF2D90101 pair takes is decided by 0x004AD280 answering one: on
// one it is a single entry, otherwise it is entry zero plus entry one.
//
// The value at +0x11C is rotated into +0x118 and the old +0x118 into +0x11C --
// a raw word move, which is why it goes through StoreWord -- while the same
// value, still at full width on the coprocessor stack, feeds the running
// average at +0x120 and is stored narrowed into +0x68. That distinction is the
// reason the original writes it with `fst` rather than `fstp`, and it happens
// four more times further down: +0x90/+0x94/+0x9C all take the same number,
// +0x74 and +0x80 take the answer of the virtual slot at +0x34, and
// +0x154/+0x160 take the last one.
//
// The global at 0x009142DC is read twice and read differently: as a word into
// +0x64 at the head, and as a float at the tail. Both readings are the
// original's, so both are written out as they stand.

namespace nfs::audio {
using namespace shift;
namespace {

// 0x00454810 and 0x006269B0 are ours; the original reaches them by address.
using GetValueFn = void* NFS_THISCALL(void* owner, unsigned key, int index);
using DefaultFn = void*(int width);
// 0x004AD280 -- thiscall, no stack arguments, bare `ret`; answers in eax.
using ModeFn = int NFS_THISCALL(void* record);
// slot +0x34 of the object reached through +0x28 and +0x30; its answer stays
// wide in st(0).
using MeasureFn = long double NFS_THISCALL(void* self);

constexpr auto kGate = NFS_DATA_LOCATION(rdata_00894B60);     // 3000.0f
constexpr auto kFresh = NFS_DATA_LOCATION(earlySharedFloat0p05);    // 0.05f
constexpr auto kStale = NFS_DATA_LOCATION(sharedFloat0p95);    // 0.95f
constexpr auto kOffset = NFS_DATA_LOCATION(sharedFloat1200);   // 1200.0f
constexpr auto kMilli = NFS_DATA_LOCATION(earlySharedFloat0p001);    // 0.001f
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);     // 0.0f
constexpr auto kShared = NFS_DATA_LOCATION(bss_009142DC);

constexpr unsigned kBlockKey = 0xf040e6b0u;
constexpr unsigned kPairKey = 0xf2d90101u;
constexpr unsigned kLastKey = 0xcb89b8c8u;

inline unsigned LoadWord(void* base, unsigned offset) {
    unsigned word;
    __builtin_memcpy(&word, static_cast<unsigned char*>(base) + offset,
                     sizeof word);
    return word;
}

inline float FloatAt(unsigned address) {
    float value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address),
                     sizeof value);
    return value;
}

inline void* Ask(void* record, unsigned key, int index, int width) {
    void* found = ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(record, key, index);
    if (found == nullptr) {
        found = ::nfs::CodeAt<DefaultFn>(0x006269b0u)(width);
    }
    return found;
}

}  // namespace

void ShiftSoundController::BeginUpShift() {
    void* const holder = voice;

    ::nfs::StoreWord(&postActive, 0, 0);
    ::nfs::StoreWord(&postPitch, 0, 0);
    ::nfs::StoreWord(&postPitchTarget, 0, 0);
    ::nfs::StoreWord(&unk_48, 0, 0);
    ::nfs::StoreWord(&unk_4c, 0, 0);
    ::nfs::StoreWord(&postLevel, 0, 0);
    ::nfs::StoreWord(&postLevelTarget, 0, 0);
    ::nfs::StoreWord(&state, 0, 0);
    ::nfs::StoreWord(&enteredState, 0, 0);

    void* const measured = At<void*>(holder, 0x30);
    if (At<float>(measured, 0x2c) < Global<float>(NFS_LOCATION_ADDRESS(kGate))) {
        return;
    }

    this->state = 1;
    enteredState = 1;

    const long double fresh = At<float>(holder, 0x11c);
    initialRpm = static_cast<float>(fresh);
    const unsigned previous = LoadWord(holder, 0x118);
    At<float>(holder, 0x118) = static_cast<float>(fresh);
    ::nfs::StoreWord(holder, 0x11c, previous);
    At<float>(holder, 0x120) = static_cast<float>(
        fresh * static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kFresh))) +
        static_cast<long double>(At<float>(holder, 0x120)) *
            static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kStale))));

    ::nfs::StoreWord(&stamp, 0, Global<unsigned>(NFS_LOCATION_ADDRESS(kShared)));

    void* const record = pattern;
    void* const block = Ask(record, kBlockKey, 0, 0x40);
    void* const leading = Ask(pattern, kPairKey, 0, 4);
    void* const following = Ask(pattern, kPairKey, 0, 4);

    const int first = At<short>(leading, 0x00);
    const int second = At<short>(following, 0x02);
    FillGraph(
        block, graphPoints, 7,
        static_cast<float>(second), static_cast<float>(first));

    ::nfs::StoreWord(&elapsedMilliseconds, 0, 0);
    curveIndex = 0;
    referenceRpm = static_cast<unsigned short>(
        ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(initialRpm)));
    ::nfs::StoreWord(&rpmRamp.shape, 0, 0);
    rpmRamp.to = initialRpm;
    rpmRamp.complete = 0;
    ::nfs::StoreWord(&rpmRamp.elapsed, 0, 0);
    rpmRamp.from = initialRpm;
    rpmRamp.value = initialRpm;
    ::nfs::StoreWord(&rpmRamp.duration, 0, 0x3c23d70au);
    ::nfs::StoreWord(&engageRamp.duration, 0, 0x3a83126fu);
    ::nfs::StoreWord(&engageRamp.to, 0, 0);
    ::nfs::StoreWord(&engageRamp.from, 0, 0);
    ::nfs::StoreWord(&engageRamp.shape, 0, 0);
    engageRamp.complete = 0;
    ::nfs::StoreWord(&engageRamp.value, 0, 0);
    ::nfs::StoreWord(&engageRamp.elapsed, 0, 0);

    void* const owner = At<void*>(voice, 0x30);
    void** const table = *reinterpret_cast<void***>(owner);
    const long double reach =
        reinterpret_cast<MeasureFn*>(table[0x34 / 4])(owner);
    levelRamp.from = static_cast<float>(reach);
    levelRamp.value = static_cast<float>(reach);

    ::nfs::StoreWord(&levelRamp.duration, 0, 0x3dcccccdu);
    ::nfs::StoreWord(&levelRamp.to, 0, 0);
    ::nfs::StoreWord(&levelRamp.shape, 0, 0);
    levelRamp.complete = 0;
    ::nfs::StoreWord(&levelRamp.elapsed, 0, 0);

    long double summed;
    if (::nfs::CodeAt<ModeFn>(0x004ad280u)(pattern) == 1) {
        void* const single = Ask(pattern, kPairKey, 0, 4);
        summed = static_cast<long double>(At<short>(single, 0x02));
    } else {
        void* const low = Ask(pattern, kPairKey, 0, 4);
        void* const high = Ask(pattern, kPairKey, 1, 4);
        summed = static_cast<long double>(At<short>(high, 0x02)) +
                 static_cast<long double>(At<short>(low, 0x02));
    }
    volatile float carried = static_cast<float>(summed);

    void* const last = Ask(pattern, kLastKey, 0, 4);
    const int extra = At<short>(last, 0x02);

    const long double lowered =
        static_cast<long double>(initialRpm) -
        static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kOffset)));
    const long double standing = initialRpm;

    const int rounded = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(extra) + static_cast<long double>(carried));
    const long double scaled = static_cast<long double>(rounded) *
                               static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kMilli)));
    rpmFallRamp.duration = static_cast<float>(scaled);
    if (!(scaled > static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero))))) {
        ::nfs::StoreWord(&rpmFallRamp.duration, 0, 0x3c23d70au);
    }

    SignedWord(rpmFallRamp.shape) = 5;
    rpmFallRamp.to = static_cast<float>(lowered);
    rpmFallRamp.complete = 0;
    ::nfs::StoreWord(&rpmFallRamp.elapsed, 0, 0);
    rpmFallRamp.from = static_cast<float>(standing);
    rpmFallRamp.value = static_cast<float>(standing);

    void* const settings = At<void*>(pattern, 0x08);
    timeoutActive = 1;
    unk_5c = 1;
    upStarted = 1;
    deadline = static_cast<float>(
        static_cast<long double>(FloatAt(NFS_LOCATION_ADDRESS(kShared))) +
        static_cast<long double>(At<float>(settings, 0x34)));
}

}  // namespace nfs::audio

#endif
