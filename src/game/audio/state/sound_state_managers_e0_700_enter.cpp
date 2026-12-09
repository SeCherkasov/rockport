#include "game/audio/state/sound_state_managers_e0_700.h"

namespace nfs::audio {
void* NFS_THISCALL CSTATEMGR_Base_CreateState(void*, unsigned, unsigned);

namespace {

// Capture the table before PUSH; fetch the virtual target with one pending
// word. Stable EBP keeps the input address independent of the moving ESP.
template <unsigned kind>
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void OpenState(void* state) {
    asm volatile(
        "mov %[state],%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "push $%c[kind]\n\t"
        "call *4(%%eax)"
        : : [state] "m"(state), [kind] "i"(kind)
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

void SoundStateManager8986E0::EnterWorld() {
    void* const state = CSTATEMGR_Base_CreateState(this, 0, 3);
    OpenState<3>(state);
    // Native4E60B8 reloads this held state's table after Open. Unlike the
    // 8986A0 owner, enteredWorld is published only after Reset returns.
    ResetState(state);
    static_cast<volatile SoundStateManager8986E0*>(this)->enteredWorld = 1;
}

void SoundStateManager898700::EnterWorld() {
    void* const state = CSTATEMGR_Base_CreateState(this, 0, 1);
    OpenState<1>(state);
    static_cast<volatile SoundStateManager898700*>(this)->enteredWorld = 1;
}

}  // namespace nfs::audio
