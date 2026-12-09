#include "game/audio/vehicle/windnoise_sound.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
struct WindNoiseEntry {
    __attribute__((noipa)) static WindNoiseSound* Delete(WindNoiseSound* sound, const volatile WindNoiseWord& flags) {
        return sound->Delete(flags);
    }
};
unsigned WindNoiseSound::TypeInfo() { return NFS_AT(data_008EFABC); }
unsigned WindNoiseSound::TypeName() { return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFAC0)); }
int WindNoiseSound::PlayerKind(unsigned code) { return code == 0 ? 14 : code == 1 ? 13 : -1; }
unsigned WindNoiseSound::Zero() { return 0; }
unsigned WindNoiseType() { return WindNoiseSound::TypeInfo(); }
unsigned WindNoiseName() { return WindNoiseSound::TypeName(); }
unsigned WindNoiseZero() { return WindNoiseSound::Zero(); }
int NFS_STDCALL Kind_4db370(unsigned code) { return WindNoiseSound::PlayerKind(code); }
void NFS_THISCALL Bind_4db390(void* self, void* player) { static_cast<WindNoiseSound*>(self)->BindPlayer(player); }
void NFS_THISCALL Attach_4db3e0(void* self, void* source) { static_cast<WindNoiseSound*>(self)->AttachSource(source); }
void NFS_THISCALL Start_4db430(void* self) { static_cast<WindNoiseSound*>(self)->Start(); }
void NFS_THISCALL Stop_4e6850(void* self) { static_cast<WindNoiseSound*>(self)->Stop(); }
void NFS_THISCALL Update_4db580(void* self, unsigned /*unread*/) { static_cast<WindNoiseSound*>(self)->Update(); }
void* NFS_THISCALL Publish_4ed740(void* self) { return static_cast<WindNoiseSound*>(self)->Publish(); }
__attribute__((naked)) void NFS_THISCALL Flush_4f3fa0([[maybe_unused]] void* self) {
    asm volatile("movb 8(%%ecx), %%al\n\ttestb %%al, %%al\n\tje 1f\n\t"
        "movl 0x104(%%ecx), %%eax\n\ttestl %%eax, %%eax\n\tje 1f\n\tjmp %P[publish]\n\t1: ret"
        : : [publish] "i"(&Publish_4ed740) : "memory");
}
WindNoiseSound* NFS_THISCALL Construct_4f5890(void* self) { return static_cast<WindNoiseSound*>(self)->Construct(); }
void NFS_THISCALL Destroy_4f58f0(void* self) { static_cast<WindNoiseSound*>(self)->Destroy(); }
WindNoiseSound* New_4f7bf0(unsigned end) { return WindNoiseSound::Create(end); }
__attribute__((naked)) WindNoiseSound* NFS_THISCALL Delete_4f7c40(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&WindNoiseEntry::Delete) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004db320, nfs::audio::WindNoiseType);
NFS_DIAGNOSTIC_CODE(0x004db320, nfs::audio::WindNoiseType);

NFS_BIND_CODE(0x004db330, nfs::audio::WindNoiseName);
NFS_DIAGNOSTIC_CODE(0x004db330, nfs::audio::WindNoiseName);

NFS_BIND_CODE(0x004db370, nfs::audio::Kind_4db370);
NFS_DIAGNOSTIC_CODE(0x004db370, nfs::audio::Kind_4db370);

NFS_BIND_CODE(0x004db390, nfs::audio::Bind_4db390);
NFS_DIAGNOSTIC_CODE(0x004db390, nfs::audio::Bind_4db390);

NFS_BIND_CODE(0x004db3d0, nfs::audio::WindNoiseZero);
NFS_DIAGNOSTIC_CODE(0x004db3d0, nfs::audio::WindNoiseZero);

NFS_BIND_CODE(0x004db3e0, nfs::audio::Attach_4db3e0);
NFS_DIAGNOSTIC_CODE(0x004db3e0, nfs::audio::Attach_4db3e0);

NFS_BIND_CODE(0x004db430, nfs::audio::Start_4db430);
NFS_DIAGNOSTIC_CODE(0x004db430, nfs::audio::Start_4db430);

NFS_BIND_CODE(0x004e6850, nfs::audio::Stop_4e6850);
NFS_DIAGNOSTIC_CODE(0x004e6850, nfs::audio::Stop_4e6850);

NFS_BIND_CODE(0x004db580, nfs::audio::Update_4db580);
NFS_DIAGNOSTIC_CODE(0x004db580, nfs::audio::Update_4db580);

NFS_BIND_CODE(0x004ed740, nfs::audio::Publish_4ed740);
NFS_DIAGNOSTIC_CODE(0x004ed740, nfs::audio::Publish_4ed740);

NFS_BIND_CODE(0x004f3fa0, nfs::audio::Flush_4f3fa0);
NFS_DIAGNOSTIC_CODE(0x004f3fa0, nfs::audio::Flush_4f3fa0);

NFS_BIND_CODE(0x004f5890, nfs::audio::Construct_4f5890);
NFS_DIAGNOSTIC_CODE(0x004f5890, nfs::audio::Construct_4f5890);

NFS_BIND_CODE(0x004f58f0, nfs::audio::Destroy_4f58f0);
NFS_DIAGNOSTIC_CODE(0x004f58f0, nfs::audio::Destroy_4f58f0);

NFS_BIND_CODE(0x004f7bf0, nfs::audio::New_4f7bf0);
NFS_DIAGNOSTIC_CODE(0x004f7bf0, nfs::audio::New_4f7bf0);

NFS_BIND_CODE(0x004f7c40, nfs::audio::Delete_4f7c40);
NFS_DIAGNOSTIC_CODE(0x004f7c40, nfs::audio::Delete_4f7c40);
