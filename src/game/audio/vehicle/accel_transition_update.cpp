#if defined(__x86_64__)
#include "game/audio/vehicle/accel_transition_controller.h"
namespace nfs::audio {
void AccelTransitionController::UpdateRpm(unsigned step) {UpdateTransitionRpm(*this,step);}
void AccelTransitionController::UpdateTorque(unsigned step) {UpdateTransitionTorque(*this,step);}
void AccelTransitionController::AdvanceTransitions(volatile unsigned& step) {AdvanceAccelerationTransitions(*this,step);}
void AccelTransitionController::Update(const volatile unsigned& step) {UpdateAccelerationTransition(*this,step);}
}
#else
#include "game/audio/vehicle/accel_transition_detail.h"
#include "game/attrib/instances/attrib.h"

namespace nfs::audio {
void NFS_THISCALL Construct_4b02b0(void*, void*, void*, int, void*);
using namespace acceldetail;
namespace {
void* RampLengthRecord(void* handle) {
    void* record = attrib::GetValuePtr(handle, 0x49fb8ce5u, 0);
    if (record == nullptr) record = attrib::DefaultValuePtr(4);
    return record;
}
unsigned RoundedWord(long double value) {
    volatile float rounded = static_cast<float>(value);
    return Word(const_cast<const float*>(&rounded));
}
// The native mixer observes three pending Initialize words. Keep CFA based on
// EBP while the packet changes ESP; noinline keeps this asm in that frame.
__attribute__((noinline, optimize("no-omit-frame-pointer")))
void InitializeFromMixer(InterpolationLine* line, void* source,
                         unsigned target, int milliseconds, unsigned shape) {
    asm volatile(
        "pushl %[shape]\n\t"
        "pushl %[time]\n\t"
        "pushl %[target]\n\t"
        "movl %[source], %%ecx\n\t"
        "movl (%%ecx), %%eax\n\t"
        "call *0x44(%%eax)\n\t"
        "pushl %%ecx\n\t"
        "fstps (%%esp)\n\t"
        "movl %[line], %%ecx\n\t"
        "call %P[initialize]"
        :
        : [line] "S"(line), [source] "r"(source), [target] "m"(target),
          [time] "m"(milliseconds), [shape] "m"(shape),
          [initialize] "i"(&Construct_4b02b0)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}
}

// 0x004bccd0: states 1/3 carry a rounded RPM word across the line callback.
void AccelTransitionController::UpdateRpm(unsigned stepWord) {
    const unsigned index = static_cast<unsigned>(state) - 1u;
    if (index > 3) return;
    if (state == AccelTransitionState::IdleRise) {
        rpm.Advance(stepWord);
        return;
    }
    void* const sampler = base.car;
    if (state == AccelTransitionState::Release) {
        rpm.AdvanceTo(stepWord, Word(static_cast<unsigned char*>(sampler) + 0x64));
        return;
    }
    const unsigned sampled = RoundedWord(At<float>(sampler, 0x64));
    Store(&rpm.to, sampled);
    rpm.Advance(stepWord);
    if (rpm.complete != 0) Store(&rpm.value, sampled);
}

// 0x004bcd50: the reset endpoint is a fresh raw sampler read after Advance.
void AccelTransitionController::UpdateTorque(unsigned stepWord) {
    if (static_cast<unsigned>(state) - 1u > 3u) return;
    const unsigned sampled = RoundedWord(At<float>(base.car, 0x60));
    Store(&torque.to, sampled);
    torque.Advance(stepWord);
    if (torque.complete != 0) Store(&torque.value, sampled);
    if (torque.complete != 0) {
        const unsigned endpoint = Word(static_cast<unsigned char*>(base.car) + 0x60);
        torque.Initialize(endpoint, endpoint, 0, 0);
    }
}

// 0x004bcdc0: keep the step once, while its real incoming cell is reused for
// the sampled RPM before each mixer callback (0x004bce30 / 0x004bceab).
void AccelTransitionController::AdvanceTransitions(volatile unsigned& argument) {
    const unsigned heldStep = argument;
    gain.Advance(heldStep);
    UpdateRpm(heldStep);
    UpdateTorque(heldStep);
    if (state == AccelTransitionState::Inactive) return;

    if (At<unsigned char>(base.car, 0x68) == 0 && state != AccelTransitionState::Release) {
        const void* const lengthRecord = RampLengthRecord(attributes);
        const unsigned target = Word(static_cast<unsigned char*>(base.car) + 0x64);
        const int length = At<int>(lengthRecord, 0);
        argument = target;
        void* const source = mixer;
        InitializeFromMixer(&rpm, source, target, length, 5);

        // Publish Release before the attribute callback; its result is read
        // before the gain endpoint, which the callback may have changed.
        void* const nextHandle = attributes;
        state = AccelTransitionState::Release;
        const void* const nextLength = RampLengthRecord(nextHandle);
        const int gainLength = At<int>(nextLength, 0);
        gain.Initialize(Word(&gain.value), 0, gainLength, 0);
    }

    // Retain the repeated native guard: callbacks above can change its state.
    if (At<unsigned char>(base.car, 0x68) == 0 && state != AccelTransitionState::Release) {
        void* const sampler = base.car;
        void* const source = mixer;
        state = AccelTransitionState::Release;
        const unsigned target = Word(static_cast<unsigned char*>(sampler) + 0x64);
        argument = target;
        InitializeFromMixer(&rpm, source, target, 100, 0);
        gain.Initialize(Word(&gain.value), 0, 100, 0);
    }

    const auto current = state;
    if (static_cast<unsigned>(current) - 1u > 3u) return;
    if (current == AccelTransitionState::IdleRise) {
        if (rpm.complete == 0) return;
        void* const handle = attributes;
        state = AccelTransitionState::IdleSettle;
        const int length = At<int>(At<void*>(handle, 8), 4);
        const unsigned target = Word(static_cast<unsigned char*>(base.car) + 0x64);
        rpm.Initialize(Word(&rpm.value), target, length, 0);
        const int gainLength = At<int>(At<void*>(attributes, 8), 4);
        gain.Initialize(Word(&gain.value), 0, gainLength, 0);
        return;
    }
    if (rpm.complete != 0) state = AccelTransitionState::Inactive;
}

// 0x004c5860 reads S4 only at 0x004c58ea, after all transition callbacks.
void AccelTransitionController::Update(const volatile unsigned& stepWord) {
    if (At<int>(base.owner, 0x14) == 3) return;
    const unsigned char previous = grounded;
    void* const sampler = base.car;
    static_cast<volatile AccelTransitionController*>(this)->unk_94 = 0;
    wasGrounded = previous;
    const unsigned char current = At<unsigned char>(sampler, 0x68);
    grounded = current;
    static_cast<volatile AccelTransitionController*>(this)->unk_94 = 0;
    if (current != 0) {
        if (previous == 0) {
            if (CanBeginIdle()) BeginIdle();
            else if (CanBeginAcceleration()) BeginAcceleration();
        }
        if (grounded != 0) {
            volatile unsigned argument = stepWord;
            AdvanceTransitions(argument);
            return;
        }
    }
    if (wasGrounded != 0 && CanPlayEngineOff()) At<unsigned char>(shifting, 0x30) = 1;
    volatile unsigned argument = stepWord;
    AdvanceTransitions(argument);
}
}  // namespace nfs::audio
#endif
