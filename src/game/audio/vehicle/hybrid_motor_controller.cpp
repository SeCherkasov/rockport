#if defined(__x86_64__)
#include "game/audio/vehicle/hybrid_motor_controller.h"
namespace nfs::audio {
void HybridMotorController::SetRange() { SetHybridSoundRange(*this); }
void HybridMotorController::UpdateVolumeRedlining() { UpdateHybridSoundRedlining(*this); }
void HybridMotorController::UpdateParameters() { UpdateHybridSoundParameters(*this); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/controllers/sound_controller.h"
#include "game/audio/vehicle/hybrid_motor_controller.h"
#include "core/field.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::audio {
namespace {
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template<class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using Range4b4b60AskFn = unsigned NFS_THISCALL(void*);
using Hybrid4c5900ValueFn = long double NFS_THISCALL(void*);
long double Wide4aed40(float value) { return value; }

int RecordKind(void* record) {
    void* answer = Slot<void* NFS_THISCALL(void*)>(record, 4)(record);
    return (At<int>(answer, 0) >> 4) & 0xfff;
}
}  // namespace

// 0x004B4B60, 192 bytes. vtable 0x00896CBC slot 5: the base part takes
// the argument (0x004D6270, thiscall, `ret 0x4`), +0x24 = slot +0x40 of
// the owner +0x18 (thiscall). With r = +0xD8 of the owner and its unsigned
// words +0x60 (start) and +0x4C (end) converted exactly (`fild` plus
// 2^32, ds:0x00891214, when negative) and the signed difference
// d = end - start (`fild` at 0x004B4BB1): +0x54 = start, +0x5C =
// d * r+0x58 + start, +0x64 = end - d * r+0x50, +0x6C = end, each rounded
// once by `fstp`; +0x58 and +0x70 = 0, +0x60 and +0x68 = 1.0f.
// Thiscall, `ret 0x4`.
void HybridMotorController::SetRange(unsigned value) {
    base.AttachSource(reinterpret_cast<unsigned*>(value));
    void* const owner = base.car;
    this->field_24 = Slot<Range4b4b60AskFn>(owner, 0x40)(owner);
    void* const range = At<void*>(base.car, 0xd8);
    const unsigned start = At<unsigned>(range, 0x60);
    const int span = static_cast<int>(At<unsigned>(range, 0x4c) - start);
    this->field_54 =
        static_cast<float>(static_cast<long double>(start));
    this->field_58 = 0.0f;
    const long double wide_span = span;
    this->field_5c = static_cast<float>(
        wide_span * At<float>(range, 0x58) +
        static_cast<long double>(At<unsigned>(range, 0x60)));
    this->field_60 = 1.0f;
    this->field_64 = static_cast<float>(
        static_cast<long double>(At<unsigned>(range, 0x4c)) -
        wide_span * At<float>(range, 0x50));
    this->field_68 = 1.0f;
    this->field_6c = static_cast<float>(
        static_cast<long double>(At<unsigned>(range, 0x4c)));
    this->field_70 = 0.0f;
}

// --------------------------------------------------------------- 0x004B4C60

// The same filing by kind, three kinds and no jump table: the original walks
// them with `sub`, `dec`, `dec` and falls out of the third.
void HybridMotorController::AttachController(void* record) {
    const int kind = RecordKind(record);
    if (kind == 2) {
        this->shape = record;
    } else if (kind == 3) {
        this->mode = record;
    } else if (kind == 4) {
        this->engine = record;
    }
}

// 0x004B4DD0. Rescale four counters in place by two factors held in the
// block at +0x28. Each is `fild` -- the integer reaches the coprocessor
// exactly, not through a float -- multiplied, and truncated back by _ftol,
// which is why the arithmetic is written at the register's own width.
void HybridMotorController::UpdateVolumeRedlining() {
    void* const block = this->engine;
    this->field_74 = static_cast<int>(
        static_cast<long double>(this->field_74) *
        static_cast<long double>(At<float>(block, 0xec)));
    this->field_38 = static_cast<int>(
        static_cast<long double>(this->field_38) *
        static_cast<long double>(At<float>(block, 0x108)));
    this->field_3c = static_cast<int>(
        static_cast<long double>(this->field_3c) *
        static_cast<long double>(At<float>(block, 0x108)));
    this->field_40 = static_cast<int>(
        static_cast<long double>(this->field_40) *
        static_cast<long double>(At<float>(block, 0x108)));
}

// 0x004C5900, 198 bytes. SFXCTL_HybridMotor::UpdateParams: nothing when
// the car +0x18 has no +0xD4. The sample ring is fed (0x004B4CA0,
// thiscall), and the engine +0x28 slot +0x44 (thiscall) gives a wide
// value, also rounded to the frame (`fst`). Wide at or below 0x00896480
// (mask 0x41, `jne`, NaN too) it becomes 0x00896480; otherwise the
// rounded value, capped at 0x00896D28 (mask 0x5, `jp`). The level
// ((x - 0x00896480) * 0x008970C8) * (hi - lo) + lo over the words +0x98,
// +0x9C of [car+0xD8] stays wide up to the one `fstp` to +0xB8. Car +0xA8
// of 1 picks the single mix (0x004BD160), else the dual (0x004BD650), both
// thiscall `ret 0x4`, then redlining (0x004B4DD0). Thiscall, `ret 0x4`.
void HybridMotorController::UpdateParameters() {
    if (At<void*>(base.car, 0xd4) == nullptr) {
        return;
    }
    FeedSamples();
    void* const engine = this->engine;
    const long double value = Slot<Hybrid4c5900ValueFn>(engine, 0x44)(engine);
    volatile float rounded = static_cast<float>(value);
    const float low = NFS_OBJ(rdata_00896480);
    float clamped;
    if (value > low) {
        clamped = rounded;
        if (NFS_OBJ(sharedFloat10000) < clamped) {
            clamped = NFS_OBJ(sharedFloat10000);
        }
    } else {
        clamped = low;
    }
    void* const car = base.car;
    void* const range = At<void*>(car, 0xd8);
    this->field_b8 =
        ((Wide4aed40(clamped) - NFS_OBJ(rdata_00896480)) *
         NFS_OBJ(rdata_008970C8)) *
            (Wide4aed40(At<float>(range, 0x9c)) - At<float>(range, 0x98)) +
        At<float>(range, 0x98);
    if (At<int>(car, 0xa8) == 1) {
        UpdateSingleMix();
    } else {
        UpdateDualMix();
    }
    UpdateVolumeRedlining();
}
}  // namespace nfs::audio

#endif
