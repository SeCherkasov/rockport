#if defined(__x86_64__)
#include "game/camera/controllers/camera_transition_state.h"
#include "game/math/scalar/nearest_turn.h"
#include <bit>
#include <emmintrin.h>
namespace nfs::camera {
namespace {
using Word = unsigned __attribute__((may_alias));
void Barrier() { asm volatile("" : : : "memory"); }
unsigned LoadRaw(const void* address) {
    const unsigned result = *static_cast<const volatile Word*>(address);
    Barrier(); return result;
}
unsigned Quiet(unsigned bits) {
    const __m128 value = _mm_castsi128_ps(_mm_cvtsi32_si128(bits));
    return unsigned(_mm_cvtsi128_si32(_mm_castps_si128(
        _mm_cvtsd_ss(_mm_setzero_ps(), _mm_cvtss_sd(_mm_setzero_pd(), value)))));
}
void CopyPrimary(CameraTransitionState::Snapshot& output,
                 const CameraTransitionState::Snapshot& input) {
    for (unsigned i = 0; i < 5; ++i) { output.primary[i] = input.primary[i]; Barrier(); }
}
void CopyAuxiliary(volatile unsigned* output, const volatile unsigned* input) {
    const unsigned y = input[1], z = input[2], x = input[0];
    output[0] = x; Barrier(); output[1] = Quiet(y); Barrier(); output[2] = Quiet(z); Barrier();
}
void Align(volatile unsigned& target, const volatile unsigned& reference) {
    const unsigned targetBits = target, referenceBits = reference;
    target = std::bit_cast<unsigned>(math::NearestTurn(
        std::bit_cast<float>(referenceBits), std::bit_cast<float>(targetBits)));
    Barrier();
}
}
const float* CameraTransitionState::SeedSnapshots(CameraTransitionSeedInput& input) {
    CopyPrimary(previous, current);
    CopyAuxiliary(previous.auxiliary, current.auxiliary);
    CopyPrimary(target, current);
    const unsigned y = current.auxiliary[1], z = current.auxiliary[2], x = current.auxiliary[0];
    target.auxiliary[0] = x; Barrier();
    const float* const place = input.place; Barrier();
    target.auxiliary[1] = Quiet(y); Barrier(); target.auxiliary[2] = Quiet(z); Barrier();
    return place;
}
void CameraTransitionState::PublishTarget(const float* place, CameraTransitionSeedInput& input) {
    for (unsigned i = 0; i < 3; ++i) { target.primary[i] = LoadRaw(place + i); Barrier(); }
    target.primary[3] = input.first; Barrier();
    target.primary[4] = input.second; Barrier();
    const float* const auxiliary = input.auxiliary; Barrier();
    const unsigned z = LoadRaw(auxiliary + 2), y = LoadRaw(auxiliary + 1), x = LoadRaw(auxiliary);
    target.auxiliary[1] = Quiet(y); Barrier(); target.auxiliary[0] = x; Barrier();
    const unsigned before = input.before; Barrier();
    target.auxiliary[2] = Quiet(z); Barrier();
    unk_12c = before; Barrier(); unk_130 = input.after; Barrier();
}
void CameraTransitionState::AlignTargetTurns() {
    Align(target.primary[0], previous.primary[0]);
    Align(target.primary[1], previous.primary[1]);
    Align(target.primary[3], previous.primary[3]);
}
void CameraTransitionState::CommitTransition(CameraTransitionSeedInput& input) {
    transitionReset = 0; Barrier(); completionParameter = input.last;
}
void CameraTransitionState::SeedFull(CameraTransitionSeedInput& input) {
    phase = 0; Barrier();
    const float* const place = SeedSnapshots(input);
    PublishTarget(place, input);
    AlignTargetTurns(); CommitTransition(input);
}
void CameraTransitionState::Preset(unsigned value) {
    const unsigned state = phase;
    if (state == 0) return;
    if (state != 1) {
        previous.primary[3] = current.primary[3]; Barrier();
        previous.primary[4] = current.primary[4]; Barrier();
        target.primary[3] = 0; Barrier();
        target.primary[4] = 0x42340000u; Barrier();
        CopyAuxiliary(previous.auxiliary, current.auxiliary);
        target.auxiliary[0] = 0; Barrier();
        target.auxiliary[1] = 0; Barrier();
        target.auxiliary[2] = 0x3f400000u; Barrier();
        Align(target.primary[3], previous.primary[3]);
        transitionReset = 0; Barrier();
        completionParameter = 0x3f0e147bu; Barrier();
    }
    phase = 1; Barrier(); presetValue = value;
}
void SeedCameraTransitionState(CameraTransitionState* state, const float* place,
    unsigned first, unsigned second, const float* auxiliary,
    unsigned last, unsigned before, unsigned after) {
    CameraTransitionSeedInput input{place, first, second, auxiliary, last, before, after};
    state->SeedFull(input);
}
}
#endif
