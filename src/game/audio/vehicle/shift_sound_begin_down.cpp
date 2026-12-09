#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/field.h"
#include "core/original.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/audio/vehicle/shift_sound_fields.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// SFXCTL_Shifting_BeginDownShift, zEAXSound.obj.

// 0x004BBF10 -- thiscall, no stack arguments, bare `ret`; one caller,
// 0x004C5510, which does not read eax afterwards, so the body answers nothing.
//
// It is a reset: two dozen fields of the object are put back to their starting
// values, and three of them take a number rather than a zero. Nothing is
// allocated and nothing is released; the one call is slot 0x34 of the settings
// object.
//
// The head is a refusal, not a null guard. `[[this+0x28]+0x30]` is the
// settings object, and while its word at +0x8C is exactly 1 the body does
// nothing at all -- the original jumps past even the `push ebx` that opens the
// work.
//
// The host at +0x28 keeps a pair of timestamps at +0x118 and +0x11C, and the
// first thing that happens is that they change places: the float at +0x11C is
// taken, published in this object at +0x68, and stored into +0x118, while the
// word that was in +0x118 goes to +0x11C. The original writes one of them with
// `fst` and the other with `mov`, so the same four bytes are a float on one
// side of the swap and a word on the other; both go through
// `::nfs::StoreWord`, because at -O3 strict aliasing would otherwise let the
// float load and the word store ignore each other.
//
// +0x120 of the host is a running average: 0.95 of what it held plus 0.05 of
// the number that just arrived, computed on the register stack and rounded
// once at the store.
//
// Slot 0x34 of the settings object answers a number that the original rounds
// twice -- `fst` into +0x74 and `fstp` into +0x80 -- so the answer is narrow
// by the time it is used and the declaration says `float`.
//
// The one interesting number is at +0x94. `[[this+0x34]+0x8]` holds a count at
// +0x44 which the original reads with `fild` and, when it is negative, repairs
// by adding 4294967296.0 -- that is a word read as unsigned, spelled the way
// MSVC spells it. The difference between +0x68 and that count is stored with
// `fst` and stays wide for the comparison that follows, so the test is on the
// wide value and what travels on is the rounded one; they are written apart
// here for that reason. `test ah,0x41` with `jne` leaves only "greater"
// falling through, so a difference not strictly above 1000.0, a NaN included,
// becomes 1000.0 exactly; otherwise it is capped at 10000.0 by `test ah,0x5`
// with `jp`, whose replacing branch is the ordered `cap < value`.
//
// +0x8C is the same shape with the opposite polarity: the count at +0x3C times
// 0.001 is stored, and `test ah,0x41` with `jp` sends "greater" and
// "unordered" past the overwrite, so anything ordered at or below zero is
// replaced by 0.01. That store is a bit pattern where the one above it is a
// float, so it goes through `::nfs::StoreWord` as well.
//
// The tail publishes +0x68 twice more, seeds three constants -- 0.05 at +0x70,
// 0.001 at +0xA8 -- puts the global at 0x009142DC plus `[[this+0x34]+0x8]+0x10`
// into +0x60, and raises the byte at +0x58 when the settings object's +0x2C is
// above 3000.0. That byte is only ever set here, never cleared.

namespace nfs::audio {
using namespace shift;
namespace {

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. Naming a local `float`
// does not narrow at -O3 when the expression is made of floats; the volatile
// slot does.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// Four bytes read as a word where the same four bytes are written as a float.
inline unsigned LoadWord(void* base, int offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// Slot 0x34 of the settings object: thiscall, no arguments, the answer in
// st(0). The original narrows it itself with `fst`, so `float` is right here.
using AskFloatFn = float NFS_THISCALL(void* self);

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);        // 0.0f
constexpr auto kDecay = NFS_DATA_LOCATION(sharedFloat0p95);       // 0.95f
constexpr auto kIntake = NFS_DATA_LOCATION(earlySharedFloat0p05);      // 0.05f
constexpr auto kWrap = NFS_DATA_LOCATION(sharedUnsigned32WrapFloat);        // 4294967296.0f
constexpr auto kFloor = NFS_DATA_LOCATION(rdata_00896480);       // 1000.0f
constexpr auto kCeiling = NFS_DATA_LOCATION(sharedFloat10000);     // 10000.0f
constexpr auto kMilli = NFS_DATA_LOCATION(earlySharedFloat0p001);       // 0.001f
constexpr auto kThreshold = NFS_DATA_LOCATION(rdata_00894B60);   // 3000.0f
constexpr auto kStamp = NFS_DATA_LOCATION(bss_009142DC);

constexpr unsigned kPointZeroFive = 0x3d4ccccdu;   // 0.05f
constexpr unsigned kPointZeroOne = 0x3c23d70au;    // 0.01f
constexpr unsigned kPointZeroZeroOne = 0x3a83126fu;  // 0.001f

}  // namespace

void ShiftSoundController::BeginDownShift() {
    void* const host = voice;
    if (At<int>(At<void*>(host, 0x30), 0x8c) == 1) {
        return;
    }

    postActive = 0;
    postPitch = 0;
    postPitchTarget = 0;
    unk_48 = 0;
    unk_4c = 0;
    postLevel = 0;
    postLevelTarget = 0;
    this->state = 4;
    enteredState = 4;

    const float arrived = At<float>(host, 0x11c);
    const unsigned displaced = LoadWord(host, 0x118);
    initialRpm = arrived;
    ::nfs::StoreWord(host, 0x118, arrived);
    ::nfs::StoreWord(host, 0x11c, displaced);
    At<float>(host, 0x120) =
        Narrow(Wide(At<float>(host, 0x120)) * Global<const float>(NFS_LOCATION_ADDRESS(kDecay)) +
               Wide(arrived) * Global<const float>(NFS_LOCATION_ADDRESS(kIntake)));

    stamp = Global<unsigned>(NFS_LOCATION_ADDRESS(kStamp));

    void* const settings = At<void*>(voice, 0x30);
    const float answer =
        reinterpret_cast<AskFloatFn*>(VtableOf(settings)[0x34 / 4])(settings);
    levelRamp.from = answer;
    levelRamp.value = answer;

    ::nfs::StoreWord(&levelRamp.duration, 0, kPointZeroFive);
    SignedWord(levelRamp.to) = 0;
    SignedWord(levelRamp.shape) = 0;
    levelRamp.complete = 0;
    SignedWord(levelRamp.elapsed) = 0;

    void* const counts = At<void*>(pattern, 0x08);
    const int raw = At<int>(counts, 0x44);
    long double repaired = static_cast<long double>(raw);
    if (raw < 0) {
        repaired = repaired + Global<const float>(NFS_LOCATION_ADDRESS(kWrap));
    }
    const long double difference = Wide(initialRpm) - repaired;
    const float differenceRounded = Narrow(difference);

    float held;
    if (difference > Global<const float>(NFS_LOCATION_ADDRESS(kFloor))) {
        const float cap = Global<const float>(NFS_LOCATION_ADDRESS(kCeiling));
        held = (cap < differenceRounded) ? cap : differenceRounded;
    } else {
        held = Global<const float>(NFS_LOCATION_ADDRESS(kFloor));
    }

    const float published = initialRpm;
    const long double rate = static_cast<long double>(At<int>(counts, 0x3c)) *
                             Global<const float>(NFS_LOCATION_ADDRESS(kMilli));
    ::nfs::StoreWord(&rpmRamp.duration, 0, Narrow(rate));
    if (rate <= Global<const float>(NFS_LOCATION_ADDRESS(kZero))) {
        ::nfs::StoreWord(&rpmRamp.duration, 0, kPointZeroOne);
    }

    SignedWord(rpmRamp.shape) = 0;
    rpmRamp.to = held;
    rpmRamp.complete = 0;
    SignedWord(rpmRamp.elapsed) = 0;
    rpmRamp.from = published;
    rpmRamp.value = published;

    ::nfs::StoreWord(&engageRamp.duration, 0, kPointZeroZeroOne);
    SignedWord(engageRamp.to) = 0;
    SignedWord(engageRamp.from) = 0;
    SignedWord(engageRamp.shape) = 0;
    engageRamp.complete = 0;
    SignedWord(engageRamp.value) = 0;
    SignedWord(engageRamp.elapsed) = 0;

    deadline =
        Narrow(Wide(Global<const float>(NFS_LOCATION_ADDRESS(kStamp))) +
               At<float>(At<void*>(pattern, 0x08), 0x10));

    void* const tail = At<void*>(voice, 0x30);
    if (At<float>(tail, 0x2c) > Global<const float>(NFS_LOCATION_ADDRESS(kThreshold))) {
        timeoutActive = 1;
    }
    unk_5c = 0;
}

}  // namespace nfs::audio

#endif
