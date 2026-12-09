#include "game/audio/legacy/soundcop.h"
#include "game/car/effects/soundcar.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) void NFS_THISCALL SoundCop::DestroyEntry(void*) {
    asm volatile("jmp %P0" :: "i"(&car::SoundCar::DestroyEntry));
}
void* SoundCop::DeleteIncoming(SoundCop* cop,
                              const volatile unsigned char* originalFlags) {
    DestroyEntry(cop);
    // Native6B4A68 tests the original first-formal BYTE after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && cop != nullptr) {
        memory::FastMemFree(memory::kFastMem, cop, sizeof(*cop), nullptr);
    }
    return cop;
}
__attribute__((naked, noipa)) void* NFS_THISCALL SoundCop::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SoundCop::DeleteIncoming) : "memory");
}
__attribute__((naked, noipa)) void* NFS_THISCALL SoundCop::DeletePrimaryEntry(void*, unsigned) {
    asm volatile("subl $0x08,%%ecx\n\tjmp %P0" :: "i"(&SoundCop::DeleteEntry));
}
__attribute__((naked, noipa)) void* NFS_THISCALL SoundCop::DeleteListenerEntry(void*, unsigned) {
    asm volatile("subl $0x4c,%%ecx\n\tjmp %P0" :: "i"(&SoundCop::DeleteEntry));
}
__attribute__((naked, noipa)) void* NFS_THISCALL SoundCop::DeleteTaskListenerEntry(void*, unsigned) {
    asm volatile("subl $0x54,%%ecx\n\tjmp %P0" :: "i"(&SoundCop::DeleteEntry));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x006b4a90, nfs::audio::SoundCop::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b4a90, nfs::audio::SoundCop::DestroyEntry);
NFS_BIND_CODE(0x006b4a60, nfs::audio::SoundCop::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b4a60, nfs::audio::SoundCop::DeleteEntry);
NFS_BIND_CODE(0x006b4a30, nfs::audio::SoundCop::DeletePrimaryEntry);
NFS_DIAGNOSTIC_CODE(0x006b4a30, nfs::audio::SoundCop::DeletePrimaryEntry);
NFS_BIND_CODE(0x006b4a40, nfs::audio::SoundCop::DeleteListenerEntry);
NFS_DIAGNOSTIC_CODE(0x006b4a40, nfs::audio::SoundCop::DeleteListenerEntry);
NFS_BIND_CODE(0x006b4a50, nfs::audio::SoundCop::DeleteTaskListenerEntry);
NFS_DIAGNOSTIC_CODE(0x006b4a50, nfs::audio::SoundCop::DeleteTaskListenerEntry);
