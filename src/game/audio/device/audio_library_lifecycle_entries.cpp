#include "game/audio/device/audio_library_lifecycle.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int AudioLibraryLifecycle::Start(void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StartIncoming) : "memory");
}
}  // namespace nfs::audio
NFS_BIND_CODE(0x0081e6eb, nfs::audio::AudioLibraryLifecycle::Shutdown);
NFS_DIAGNOSTIC_CODE(0x0081e6eb, nfs::audio::AudioLibraryLifecycle::Shutdown);
NFS_BIND_CODE(0x0081e784, nfs::audio::AudioLibraryLifecycle::BuildVoiceTables);
NFS_DIAGNOSTIC_CODE(0x0081e784, nfs::audio::AudioLibraryLifecycle::BuildVoiceTables);
NFS_BIND_CODE(0x0081e874, nfs::audio::AudioLibraryLifecycle::Start);
NFS_DIAGNOSTIC_CODE(0x0081e874, nfs::audio::AudioLibraryLifecycle::Start);
