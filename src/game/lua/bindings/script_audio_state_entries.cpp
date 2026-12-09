#include "game/lua/bindings/script_audio_state.h"
#include "core/hook.h"

namespace nfs::lua {
// The first input word is reread on every row; the second is held from entry.
void __attribute__((naked, noipa)) ScriptAudioState::SetFlag(const char*, unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $8,%%esp\n\tpushl 12(%%ebp)\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "call %P[body]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&ScriptAudioState::SetFlagIncoming) : "memory");
}
} // namespace nfs::lua

NFS_BIND_CODE(0x006048e0, nfs::lua::ScriptAudioState::SetFlag);
NFS_DIAGNOSTIC_CODE(0x006048e0, nfs::lua::ScriptAudioState::SetFlag);
NFS_BIND_CODE(0x00604a00, nfs::lua::ScriptAudioState::IsCopSpeechPlaying);
NFS_DIAGNOSTIC_CODE(0x00604a00, nfs::lua::ScriptAudioState::IsCopSpeechPlaying);
