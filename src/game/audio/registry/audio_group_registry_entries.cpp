#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) void AudioGroupRegistry::InstallCallbacks(unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&InstallCallbacksIncoming) : "memory");
}
__attribute__((naked, noipa)) int AudioGroupRegistry::SetEntryByte(unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SetEntryByteIncoming) : "memory");
}
// A full sixteen-byte key is not terminated. Preserve the original subsequent
// result/index words and caller frame while SameName walks the raw key bytes.
__attribute__((naked, noipa)) int AudioGroupRegistry::SetNamedValue(unsigned, const char*, unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tsubl $24,%%esp\n\t"
        "leal -24(%%ebp),%%eax\n\tpushl %%eax\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "call %c[body]\n\tleave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&SetNamedValueIncoming) : "memory");
}
__attribute__((naked, noipa)) int AudioGroupRegistry::GetNamedValue(unsigned, const char*, unsigned*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tsubl $28,%%esp\n\t"
        "leal -28(%%ebp),%%eax\n\tpushl %%eax\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "call %c[body]\n\tleave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&GetNamedValueIncoming) : "memory");
}
__attribute__((naked, noipa)) int AudioGroupRegistry::SetControl(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SetControlIncoming) : "memory");
}
__attribute__((naked, noipa)) void AudioGroupRegistry::SetGroupParameters(unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SetGroupParametersIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00829410, nfs::audio::AudioGroupRegistry::Acquire);
NFS_DIAGNOSTIC_CODE(0x00829410, nfs::audio::AudioGroupRegistry::Acquire);
NFS_BIND_CODE(0x00829450, nfs::audio::AudioGroupRegistry::Release);
NFS_DIAGNOSTIC_CODE(0x00829450, nfs::audio::AudioGroupRegistry::Release);
NFS_BIND_CODE(0x008294e0, nfs::audio::AudioGroupRegistry::InstallCallbacks);
NFS_DIAGNOSTIC_CODE(0x008294e0, nfs::audio::AudioGroupRegistry::InstallCallbacks);
NFS_BIND_CODE(0x00828f90, nfs::audio::AudioGroupRegistry::SetEntryByte);
NFS_DIAGNOSTIC_CODE(0x00828f90, nfs::audio::AudioGroupRegistry::SetEntryByte);
NFS_BIND_CODE(0x00829640, nfs::audio::AudioGroupRegistry::SetNamedValue);
NFS_DIAGNOSTIC_CODE(0x00829640, nfs::audio::AudioGroupRegistry::SetNamedValue);
NFS_BIND_CODE(0x00829750, nfs::audio::AudioGroupRegistry::GetNamedValue);
NFS_DIAGNOSTIC_CODE(0x00829750, nfs::audio::AudioGroupRegistry::GetNamedValue);
NFS_BIND_CODE(0x00829870, nfs::audio::AudioGroupRegistry::SetControl);
NFS_DIAGNOSTIC_CODE(0x00829870, nfs::audio::AudioGroupRegistry::SetControl);
NFS_BIND_CODE(0x00829b50, nfs::audio::AudioGroupRegistry::SetGroupParameters);
NFS_DIAGNOSTIC_CODE(0x00829b50, nfs::audio::AudioGroupRegistry::SetGroupParameters);
NFS_BIND_CODE(0x0082a1d0, nfs::audio::AudioGroupRegistry::FindRecord);
NFS_DIAGNOSTIC_CODE(0x0082a1d0, nfs::audio::AudioGroupRegistry::FindRecord);
