#include "game/audio/vehicle/helicopter_effect_sound.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
struct HelicopterEffectEntry {
    __attribute__((noipa)) static HelicopterEffectSound* Delete(
        HelicopterEffectSound* sound, const volatile HelicopterEffectWord& flags) {
        return sound->Delete(flags);
    }
};
unsigned HelicopterEffectSound::TypeInfo() { return NFS_AT(data_008EFD68); }
unsigned HelicopterEffectSound::TypeName() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFD6C));
}
int HelicopterEffectSound::PlayerKind(unsigned value) { return value != 0 ? -1 : 0; }
void HelicopterEffectSound::Tick() {}
unsigned HelicopterEffectType() { return HelicopterEffectSound::TypeInfo(); }
unsigned HelicopterEffectName() { return HelicopterEffectSound::TypeName(); }
int NFS_STDCALL Kind_4dfd90(unsigned value) { return HelicopterEffectSound::PlayerKind(value); }
void NFS_STDCALL Tick_4dfdf0(unsigned /*unread*/) { HelicopterEffectSound::Tick(); }
void NFS_THISCALL Bind_4dfda0(void* self, void* player) {
    static_cast<HelicopterEffectSound*>(self)->BindHelicopter(player);
}
void NFS_THISCALL CreateVoice_4dfce0(void* self) { static_cast<HelicopterEffectSound*>(self)->CreateVoice(); }
void NFS_THISCALL Stop_4e7d00(void* self) { static_cast<HelicopterEffectSound*>(self)->Stop(); }
void NFS_THISCALL ProcessUpdate_4f0840(void* self) { static_cast<HelicopterEffectSound*>(self)->ProcessUpdate(); }
// Keep virtual slot 8 dispatch and the caller's physical incoming stack.
__attribute__((naked)) void NFS_THISCALL Flush_4dfd80([[maybe_unused]] void* self) {
    asm volatile("movl (%%ecx), %%eax\n\tjmp *0x20(%%eax)" : : : "memory");
}
HelicopterEffectSound* NFS_THISCALL Construct_4f70d0(void* self) {
    return static_cast<HelicopterEffectSound*>(self)->Construct();
}
void NFS_THISCALL Destroy_4f7130(void* self) { static_cast<HelicopterEffectSound*>(self)->Destroy(); }
HelicopterEffectSound* New_4f8bc0(unsigned end) { return HelicopterEffectSound::Create(end); }
__attribute__((naked)) HelicopterEffectSound* NFS_THISCALL Delete_4f8c10(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&HelicopterEffectEntry::Delete) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004dfc80, nfs::audio::HelicopterEffectType);
NFS_DIAGNOSTIC_CODE(0x004dfc80, nfs::audio::HelicopterEffectType);
NFS_BIND_CODE(0x004dfc90, nfs::audio::HelicopterEffectName);
NFS_DIAGNOSTIC_CODE(0x004dfc90, nfs::audio::HelicopterEffectName);
NFS_BIND_CODE(0x004dfce0, nfs::audio::CreateVoice_4dfce0);
NFS_DIAGNOSTIC_CODE(0x004dfce0, nfs::audio::CreateVoice_4dfce0);
NFS_BIND_CODE(0x004dfd80, nfs::audio::Flush_4dfd80);
NFS_DIAGNOSTIC_CODE(0x004dfd80, nfs::audio::Flush_4dfd80);
NFS_BIND_CODE(0x004dfd90, nfs::audio::Kind_4dfd90);
NFS_DIAGNOSTIC_CODE(0x004dfd90, nfs::audio::Kind_4dfd90);
NFS_BIND_CODE(0x004dfda0, nfs::audio::Bind_4dfda0);
NFS_DIAGNOSTIC_CODE(0x004dfda0, nfs::audio::Bind_4dfda0);
NFS_BIND_CODE(0x004dfdf0, nfs::audio::Tick_4dfdf0);
NFS_DIAGNOSTIC_CODE(0x004dfdf0, nfs::audio::Tick_4dfdf0);
NFS_BIND_CODE(0x004e7d00, nfs::audio::Stop_4e7d00);
NFS_DIAGNOSTIC_CODE(0x004e7d00, nfs::audio::Stop_4e7d00);
NFS_BIND_CODE(0x004f0840, nfs::audio::ProcessUpdate_4f0840);
NFS_DIAGNOSTIC_CODE(0x004f0840, nfs::audio::ProcessUpdate_4f0840);
NFS_BIND_CODE(0x004f70d0, nfs::audio::Construct_4f70d0);
NFS_DIAGNOSTIC_CODE(0x004f70d0, nfs::audio::Construct_4f70d0);
NFS_BIND_CODE(0x004f7130, nfs::audio::Destroy_4f7130);
NFS_DIAGNOSTIC_CODE(0x004f7130, nfs::audio::Destroy_4f7130);
NFS_BIND_CODE(0x004f8bc0, nfs::audio::New_4f8bc0);
NFS_DIAGNOSTIC_CODE(0x004f8bc0, nfs::audio::New_4f8bc0);
NFS_BIND_CODE(0x004f8c10, nfs::audio::Delete_4f8c10);
NFS_DIAGNOSTIC_CODE(0x004f8c10, nfs::audio::Delete_4f8c10);
