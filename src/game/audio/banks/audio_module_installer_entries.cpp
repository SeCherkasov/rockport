#include "game/audio/banks/audio_module_installer.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int AudioModuleInstaller::Prepare(void*, const char*, int, Relocate*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&PrepareIncoming) : "memory");
}
__attribute__((naked, noipa)) int AudioModuleInstaller::Begin(void*, const char*, int, Allocate*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&BeginIncoming) : "memory");
}
}  // namespace nfs::audio
NFS_BIND_CODE(0x0081d17d, nfs::audio::AudioModuleInstaller::Prepare);
NFS_DIAGNOSTIC_CODE(0x0081d17d, nfs::audio::AudioModuleInstaller::Prepare);
NFS_BIND_CODE(0x0081d2c7, nfs::audio::AudioModuleInstaller::Poll);
NFS_DIAGNOSTIC_CODE(0x0081d2c7, nfs::audio::AudioModuleInstaller::Poll);
NFS_BIND_CODE(0x0081d43f, nfs::audio::AudioModuleInstaller::Begin);
NFS_DIAGNOSTIC_CODE(0x0081d43f, nfs::audio::AudioModuleInstaller::Begin);
