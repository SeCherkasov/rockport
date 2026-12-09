#include "game/audio/state/sound_state_manager_8986a0.h"

namespace nfs::audio {
void* NFS_THISCALL CSTATEMGR_Base_CreateState(void*, unsigned, unsigned);
void NFS_THISCALL AddControls_4f2c20(void*, unsigned);

namespace {

// Both native calls capture the vptr before publishing their one-word packet.
// EBP keeps the compiler-owned parameter address stable while ESP moves.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void OpenState(void* state) {
    asm volatile(
        "mov %[state],%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "push $0xff\n\t"
        "call *4(%%eax)"
        : : [state] "m"(state)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ResetState(void* state) {
    asm volatile(
        "mov %[state],%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "push $0\n\t"
        "call *12(%%eax)"
        : : [state] "m"(state)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

}  // namespace

void* SoundStateManager8986A0::CreateOpenedState() {
    void* const state = CSTATEMGR_Base_CreateState(this, 0, 0xff);
    OpenState(state);
    return state;
}

void SoundStateManager8986A0::ActivateState(void* state) {
    // Native4F30B2 consumes mask3 before enteredWorld is published. The reset
    // reloads this held state's table after that publication and the callback.
    AddControls_4f2c20(state, 3);
    static_cast<volatile SoundStateManager8986A0*>(this)->enteredWorld = 1;
    ResetState(state);
}

void SoundStateManager8986A0::EnterWorld() {
    ActivateState(CreateOpenedState());
}

}  // namespace nfs::audio
