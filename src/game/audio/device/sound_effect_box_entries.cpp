#include "game/audio/device/sound_effect_box.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int SoundEffectBox::Create(int, int, void**) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CreateIncoming) : "memory");
}
#define NFS_BOX_ARGUMENT(body) \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[bodyTarget]\n\t" \
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" \
        : : [bodyTarget] "i"(&body) : "memory")
__attribute__((naked, noipa)) int NFS_THISCALL SoundEffectBox::SetGain(void*, float) {
    NFS_BOX_ARGUMENT(SetGainIncoming);
}
__attribute__((naked, noipa)) int NFS_THISCALL SoundEffectBox::Submit(void*, void*) {
    NFS_BOX_ARGUMENT(SubmitIncoming);
}
__attribute__((naked, noipa)) int NFS_THISCALL SoundEffectBox::Start(void*, void*) {
    NFS_BOX_ARGUMENT(StartIncoming);
}
#undef NFS_BOX_ARGUMENT
}  // namespace nfs::audio
NFS_BIND_CODE(0x0081d8de, nfs::audio::SoundEffectBox::Create);
NFS_DIAGNOSTIC_CODE(0x0081d8de, nfs::audio::SoundEffectBox::Create);
NFS_BIND_CODE(0x0081d93a, nfs::audio::SoundEffectBox::Detach);
NFS_DIAGNOSTIC_CODE(0x0081d93a, nfs::audio::SoundEffectBox::Detach);
NFS_BIND_CODE(0x0081d960, nfs::audio::SoundEffectBox::SetGain);
NFS_DIAGNOSTIC_CODE(0x0081d960, nfs::audio::SoundEffectBox::SetGain);
NFS_BIND_CODE(0x0081d9ac, nfs::audio::SoundEffectBox::Destroy);
NFS_DIAGNOSTIC_CODE(0x0081d9ac, nfs::audio::SoundEffectBox::Destroy);
NFS_BIND_CODE(0x0081da00, nfs::audio::SoundEffectBox::Submit);
NFS_DIAGNOSTIC_CODE(0x0081da00, nfs::audio::SoundEffectBox::Submit);
NFS_BIND_CODE(0x0081da5a, nfs::audio::SoundEffectBox::Submit);
NFS_DIAGNOSTIC_CODE(0x0081da5a, nfs::audio::SoundEffectBox::Submit);
NFS_BIND_CODE(0x0081da87, nfs::audio::SoundEffectBox::Start);
NFS_DIAGNOSTIC_CODE(0x0081da87, nfs::audio::SoundEffectBox::Start);
NFS_BIND_CODE(0x0081daae, nfs::audio::SoundEffectBox::Release);
NFS_DIAGNOSTIC_CODE(0x0081daae, nfs::audio::SoundEffectBox::Release);
