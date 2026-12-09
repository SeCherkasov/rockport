#include "game/car/suspension/suspensionracer_steering.h"
#include "core/hook.h"

namespace nfs::car {
void SuspensionRacer_Steering::ClearControlWords() {
    // 68df6f..68df7d: retain the observed 0/8/4 write order and raw F32 words.
    volatile auto* const state = this;
    state->clearedPrefixWords[0] = 0;
    state->clearedPrefixWords[2] = 0;
    state->clearedPrefixWords[1] = 0;
    state->referenceWords[0] = 0x42340000u;
    state->referenceWords[1] = 0x42340000u;
    state->field_14 = 0;
}

void SuspensionRacer_Steering::ResetWindowHistory() {
    first.Reset(0);
    second.Reset(0);
}

void SuspensionRacer_Steering::ClearResultWords() {
    // These publications follow both window calls, including their side effects.
    volatile auto* const state = this;
    state->clearedTailWords[0] = 0;
    state->clearedTailWords[1] = 0;
    state->clearedTailWords[2] = 0;
    state->unitWord = 0x3f800000u;
}

void SuspensionRacer_Steering::Reset() {
    ClearControlWords();
    ResetWindowHistory();
    ClearResultWords();
}

__attribute__((force_align_arg_pointer)) void NFS_THISCALL
SuspensionRacer_Steering::ResetEntry(SuspensionRacer_Steering* steering) {
    steering->Reset();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068df60, nfs::car::SuspensionRacer_Steering::ResetEntry);
NFS_DIAGNOSTIC_CODE(0x0068df60, nfs::car::SuspensionRacer_Steering::ResetEntry);
