#include "game/audio/vehicle/carsfx_siren.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::audio {
struct SirenEntry {
    __attribute__((noipa)) static SirenSound* Create(unsigned end) { return SirenSound::Create(end); }
    __attribute__((noipa)) static SirenSound* Delete(
        SirenSound* sound, const volatile unsigned& cell) { return sound->Delete(cell); }
    __attribute__((noipa)) static int Timer(
        SirenSound* sound, const volatile unsigned& cell) { return sound->StepTimer(cell); }
};
unsigned SirenType() { return SirenSound::TypeInfo(); }
unsigned SirenName() { return SirenSound::TypeName(); }
unsigned NFS_STDCALL SirenController(unsigned) { return SirenSound::Controller(); }
void NFS_STDCALL SirenAttachController(unsigned) { SirenSound::AttachController(); }
void NFS_THISCALL InitSfx_4deec0(void* self) { static_cast<SirenSound*>(self)->InitializeSfx(); }
void NFS_THISCALL SirenActivation(void* self, int) { static_cast<SirenSound*>(self)->UpdateActivation(); }
void NFS_THISCALL SirenRelease(void* self) { static_cast<SirenSound*>(self)->ReleaseVoice(); }
void NFS_THISCALL CARSFX_Siren_ProcessUpdate(void* self) { static_cast<SirenSound*>(self)->Process(); }
SirenSound* NFS_THISCALL Construct_4f6b70(void* self) { return static_cast<SirenSound*>(self)->Initialize(); }
void NFS_THISCALL Destroy_4f6bb0(void* self) { static_cast<SirenSound*>(self)->Destroy(); }
// 4F8750 reads the incoming word before the mutable label is fetched.
__attribute__((naked)) SirenSound* CARSFX_Siren_CreateObject([[maybe_unused]] unsigned end) {
    asm volatile("movl 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        "call %P[bridge]\n\tleal 4(%%esp), %%esp\n\tret"
        : : [bridge] "i"(&SirenEntry::Create));
}
__attribute__((naked)) SirenSound* NFS_THISCALL Delete_4f87c0(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[bridge]\n\tleal 8(%%esp), %%esp\n\tret $4"
        : : [bridge] "i"(&SirenEntry::Delete));
}
__attribute__((naked)) int NFS_THISCALL CountDown_4defa0(
    [[maybe_unused]] void* self, [[maybe_unused]] float step) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[bridge]\n\tleal 8(%%esp), %%esp\n\tret $4"
        : : [bridge] "i"(&SirenEntry::Timer));
}
__attribute__((naked)) void NFS_THISCALL SirenDetach([[maybe_unused]] void* self) {
    asm volatile("movl (%%ecx), %%eax\n\tjmp *0x20(%%eax)" : :);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004dee00, nfs::audio::SirenType);
NFS_DIAGNOSTIC_CODE(0x004dee00, nfs::audio::SirenType);
NFS_BIND_CODE(0x004dee10, nfs::audio::SirenName);
NFS_DIAGNOSTIC_CODE(0x004dee10, nfs::audio::SirenName);
NFS_BIND_CODE(0x004dee20, nfs::audio::SirenDetach);
NFS_DIAGNOSTIC_CODE(0x004dee20, nfs::audio::SirenDetach);
NFS_BIND_CODE(0x004dee60, nfs::audio::SirenController);
NFS_DIAGNOSTIC_CODE(0x004dee60, nfs::audio::SirenController);
NFS_BIND_CODE(0x004dee70, nfs::audio::SirenAttachController);
NFS_DIAGNOSTIC_CODE(0x004dee70, nfs::audio::SirenAttachController);
NFS_BIND_CODE(0x004deec0, nfs::audio::InitSfx_4deec0);
NFS_DIAGNOSTIC_CODE(0x004deec0, nfs::audio::InitSfx_4deec0);
NFS_BIND_CODE(0x004def30, nfs::audio::SirenActivation);
NFS_DIAGNOSTIC_CODE(0x004def30, nfs::audio::SirenActivation);
NFS_BIND_CODE(0x004defa0, nfs::audio::CountDown_4defa0);
NFS_DIAGNOSTIC_CODE(0x004defa0, nfs::audio::CountDown_4defa0);
NFS_BIND_CODE(0x004e73e0, nfs::audio::SirenRelease);
NFS_DIAGNOSTIC_CODE(0x004e73e0, nfs::audio::SirenRelease);
NFS_BIND_CODE(0x004f03a0, nfs::audio::CARSFX_Siren_ProcessUpdate);
NFS_DIAGNOSTIC_CODE(0x004f03a0, nfs::audio::CARSFX_Siren_ProcessUpdate);
NFS_BIND_CODE(0x004f6b70, nfs::audio::Construct_4f6b70);
NFS_DIAGNOSTIC_CODE(0x004f6b70, nfs::audio::Construct_4f6b70);
NFS_BIND_CODE(0x004f6bb0, nfs::audio::Destroy_4f6bb0);
NFS_DIAGNOSTIC_CODE(0x004f6bb0, nfs::audio::Destroy_4f6bb0);
NFS_BIND_CODE(0x004f8750, nfs::audio::CARSFX_Siren_CreateObject);
NFS_DIAGNOSTIC_CODE(0x004f8750, nfs::audio::CARSFX_Siren_CreateObject);
NFS_BIND_CODE(0x004f87c0, nfs::audio::Delete_4f87c0);
NFS_DIAGNOSTIC_CODE(0x004f87c0, nfs::audio::Delete_4f87c0);
