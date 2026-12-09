#include "game/audio/vehicle/accel_transition_detail.h"
#include "core/opaque.h"
#include "game/memory/allocation/heap.h"

namespace nfs::audio {
using namespace acceldetail;
namespace {
void ClearLine(InterpolationLine& line) {
    Store(&line.value, 0);
    Store(&line.elapsed, 0);
    Store(&line.from, 0);
    Store(&line.to, 0);
    Store(&line.duration, 0);
    Store(&line.shape, 0);
    line.complete = 1;
}
}

// 0x004b4650 has no derived cleanup region: nothing after base init calls out.
AccelTransitionController* AccelTransitionController::Construct() {
    base.Initialize();
    sourceInterface = nullptr;
    mixer = nullptr;
    shifting = nullptr;
    base.vtable = NFS_AT_INT(rdata_00896C84);
    ClearLine(rpm);
    ClearLine(gain);
    ClearLine(torque);
    attributes = nullptr;
    return this;
}

// 0x004b46c0, shared intermediate table before the accepted base destructor.
void AccelTransitionController::Destroy() {
    base.vtable = NFS_AT_INT(rdata_00896AF0);
    base.Destroy();
}

// 0x004bcca8 tests the physical incoming byte only after destruction returns.
AccelTransitionController* AccelTransitionController::Delete(
    AccelTransitionController* sound, const volatile unsigned char& flags) {
    sound->Destroy();
    if ((flags & 1u) != 0 && Opaque(sound) != nullptr) {
        memory::HeapFree(sound);
    }
    return sound;
}

// 0x004b46d0: reload the sampler after the virtual interface query.
void* AccelTransitionController::AttachSource(unsigned* source) {
    base.AttachSource(source);
    void* const sampler = base.car;
    sourceInterface = Slot<void* NFS_THISCALL(void*)>(sampler, 0x40)(sampler);
    attributes = static_cast<unsigned char*>(base.car) + 0x10c;
    return attributes;
}

// 0x004b4760, item +4 answers the packed emitter kind.
void AccelTransitionController::KeepEmitter(void* emitter) {
    void* const record = Slot<void* NFS_THISCALL(void*)>(emitter, 4)(emitter);
    const unsigned kind = (At<unsigned>(record, 0) >> 4) & 0xfffu;
    if (kind == 2) shifting = static_cast<ShiftSoundController*>(emitter);
    else if (kind == 4) mixer = emitter;
}

void AccelTransitionController::Reset() {
    Store(&lastBeginTime, 0);
    state = AccelTransitionState::Inactive;
    grounded = 0;
    wasGrounded = 0;
    unk_94 = 0;
}

unsigned AccelTransitionController::EmitterKind(unsigned index) {
    if (index == 0) return 4;
    if (index == 1) return 2;
    return 0xffffffffu;
}
}  // namespace nfs::audio
