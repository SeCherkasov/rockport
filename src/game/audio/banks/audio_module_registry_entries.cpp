#include "game/audio/banks/audio_module_registry.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) void AudioModuleRegistry::Bind(void*, void*, const char*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&BindIncoming) : "memory");
}
__attribute__((naked, noipa)) int AudioModuleRegistry::Release(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReleaseIncoming) : "memory");
}
}  // namespace nfs::audio
NFS_BIND_CODE(0x0081ab36, nfs::audio::AudioModuleRegistry::Bind);
NFS_DIAGNOSTIC_CODE(0x0081ab36, nfs::audio::AudioModuleRegistry::Bind);
NFS_BIND_CODE(0x0081a980, nfs::audio::AudioModuleRegistry::Release);
NFS_DIAGNOSTIC_CODE(0x0081a980, nfs::audio::AudioModuleRegistry::Release);
NFS_BIND_CODE(0x0081ab18, nfs::audio::AudioModuleRegistry::ReleaseAll);
NFS_DIAGNOSTIC_CODE(0x0081ab18, nfs::audio::AudioModuleRegistry::ReleaseAll);
NFS_BIND_CODE(0x0081aa84, nfs::audio::AudioModuleRegistry::DestroyPending);
NFS_DIAGNOSTIC_CODE(0x0081aa84, nfs::audio::AudioModuleRegistry::DestroyPending);
