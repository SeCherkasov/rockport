#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/powertrain/engineracer.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "game/car/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// A float the image carries, read through its address so that the address is
// what ends up in the instruction, as it is in the original.
inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// Widening one operand is what keeps an expression on the register stack at
// full width; naming the result `long double` on its own does not.
inline long double Wide(float value) { return value; }

inline float AsFloat(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

inline unsigned AsBits(float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

// Forcing the rounding the original's store does. A plain assignment to a
// `const float` does not round at -O3: the value stays in an x87 register at
// full width.
inline float Rounded(long double wide) {
    volatile float slot = static_cast<float>(wide);
    return slot;
}

// The vtable is the first word of the object, and a slot is named by its byte
// offset in it -- the same number `call [edx+N]` carries.
template <class Fn>
Fn Slot(void* object, unsigned offset) {
    void* const* const table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Fn>(table[offset / 4]);
}

using FlagFn = unsigned char NFS_THISCALL (*)(void*);
using CountFn = int NFS_THISCALL (*)(void*);
using ValueFn = float NFS_THISCALL (*)(void*);
using IndexFlagFn = unsigned char NFS_THISCALL (*)(void*, int);
using IndexValueFn = float NFS_THISCALL (*)(void*, int);

using PotentialFn = int NFS_THISCALL(void*, int, unsigned);
using RatioFn = float NFS_THISCALL(void*, unsigned, int, int);
}  // namespace

// Invocation state only; raw tail offsets retain their existing interpretation.
struct EngineRacer::ShiftGradeSelection {
    EngineRacer* self;
    int gear;
    unsigned argument;
    unsigned reading;
    int result;

    bool CaptureDriver();
    bool ReadPotential();
    bool AcceptGear();
    int CompareDemand();
};

__attribute__((noipa, force_align_arg_pointer))
bool EngineRacer::ShiftGradeSelection::CaptureDriver() {
    void* const engine = self->field_34;
    if (Slot<FlagFn>(engine, 0x24)(engine) == 0) {
        result = ::nfs::CodeAt<PotentialFn>(0x00691f90u)(self, gear, argument);
        return false;
    }

    return true;
}

__attribute__((noipa, force_align_arg_pointer))
bool EngineRacer::ShiftGradeSelection::ReadPotential() {
    void* const track = reinterpret_cast<unsigned char*>(self) + 0x54;
    reading = AsBits(Rounded(Slot<ValueFn>(track, 0x4)(track)));
    if (::nfs::CodeAt<PotentialFn>(0x00691f90u)(self, gear, reading) == 1) {
        result = 1;
        return false;
    }

    void* const veto = self->field_48;
    if (Slot<FlagFn>(veto, 0x20)(veto) != 0) {
        result = 0;
        return false;
    }

    return true;
}

__attribute__((noipa, force_align_arg_pointer))
bool EngineRacer::ShiftGradeSelection::AcceptGear() {
    int settled = 1;
    if (gear == 2) {
        for (int wheel = 0; wheel < 4; ++wheel) {
            void* const wheels = At<void*>(self, 0x1d0);
            int here = 0;
            if (Slot<IndexFlagFn>(wheels, 0x24)(wheels, wheel) != 0) {
                void* const again = At<void*>(self, 0x1d0);
                if (Slot<IndexValueFn>(again, 0x30)(again, wheel) <
                    Constant(NFS_AT_INT(earlySharedFloatFour))) {
                    here = 1;
                }
            }
            settled &= here;
        }
    }

    void* const box = reinterpret_cast<unsigned char*>(self) + 0x4c;
    const int count = Slot<CountFn>(box, 0x8)(box);
    if (gear >= count || gear <= 1 || settled == 0) {
        result = 0;
        return false;
    }

    return true;
}

__attribute__((noipa, force_align_arg_pointer))
int EngineRacer::ShiftGradeSelection::CompareDemand() {
    const long double slip =
        ::nfs::CodeAt<RatioFn>(0x00693010u)(self, reading, gear, gear + 1);
    At<float>(self, 0x1bc) = static_cast<float>(slip);
    if (slip > Constant(NFS_AT_INT(sharedFloatZero))) {
        return 4;
    }
    if (slip < Constant(NFS_AT_INT(sharedFloatZero))) {
        return 5;
    }

    const float here = At<float>(self, 0x9c + static_cast<unsigned>(gear) * 4u);
    const long double above =
        Wide(::nfs::CodeAt<float NFS_THISCALL(void*, int)>(0x00692f10u)(
            self, gear + 1)) *
        Constant(NFS_AT_INT(rdata_008AAC78));
    if (Wide(here) - above < AsFloat(reading)) {
        return 3;
    }
    return 0;
}

// 6A0D90: two argument words, signed gear and untouched input or rounded reading.
__attribute__((noipa, force_align_arg_pointer))
int NFS_THISCALL EngineRacer::ChooseShift(EngineRacer* self, int gear, unsigned argument) {
    ShiftGradeSelection selection;
    selection.self = self;
    selection.gear = gear;
    selection.argument = argument;
    if (!selection.CaptureDriver()) return selection.result;
    if (!selection.ReadPotential()) return selection.result;
    if (!selection.AcceptGear()) return selection.result;
    return selection.CompareDemand();
}


namespace {
const EngineRacer& RacerEngineFromGearbox(const EngineGearbox* face) {
    return *reinterpret_cast<const EngineRacer*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(EngineRacer, gearbox));
}
}  // namespace

int NFS_THISCALL RacerEngineSelectedGearEntry(const EngineGearbox* face) {
    static_assert(offsetof(EngineRacer, selectedGear) - offsetof(EngineRacer, gearbox) == 0x38);
    return RacerEngineFromGearbox(face).selectedGear;
}

// Spline and traffic gearboxes use the fixed result in the same slot.
unsigned NFS_THISCALL EngineGearbox::FixedPendingRatio(const EngineGearbox*) {
    return 1u;
}

unsigned NFS_THISCALL RacerEnginePendingRatioEntry(const EngineGearbox* face) {
    static_assert(offsetof(EngineRacer, pendingRatio) - offsetof(EngineRacer, gearbox) == 0x138);
    return RacerEngineFromGearbox(face).pendingRatio;
}

unsigned NFS_THISCALL RacerEngineShiftStateEntry(const EngineGearbox* face) {
    static_assert(offsetof(EngineRacer, shiftState) - offsetof(EngineRacer, gearbox) == 0x13c);
    return RacerEngineFromGearbox(face).shiftState;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a0d90, nfs::car::EngineRacer::ChooseShift);
NFS_DIAGNOSTIC_CODE(0x006a0d90, nfs::car::EngineRacer::ChooseShift);

NFS_BIND_CODE(0x006a0590, nfs::car::RacerEngineSelectedGearEntry);
NFS_DIAGNOSTIC_CODE(0x006a0590, nfs::car::RacerEngineSelectedGearEntry);
NFS_BIND_CODE(0x006a1290, nfs::car::EngineGearbox::FixedPendingRatio);
NFS_DIAGNOSTIC_CODE(0x006a1290, nfs::car::EngineGearbox::FixedPendingRatio);
NFS_BIND_CODE(0x006a2cd0, nfs::car::EngineGearbox::FixedPendingRatio);
NFS_DIAGNOSTIC_CODE(0x006a2cd0, nfs::car::EngineGearbox::FixedPendingRatio);

NFS_BIND_CODE(0x006a05c0, nfs::car::RacerEnginePendingRatioEntry);
NFS_DIAGNOSTIC_CODE(0x006a05c0, nfs::car::RacerEnginePendingRatioEntry);
NFS_BIND_CODE(0x006a05d0, nfs::car::RacerEngineShiftStateEntry);
NFS_DIAGNOSTIC_CODE(0x006a05d0, nfs::car::RacerEngineShiftStateEntry);
