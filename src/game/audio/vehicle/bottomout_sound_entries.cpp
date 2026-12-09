#include "game/audio/vehicle/bottomout_sound.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
struct BottomOutEntry {
    __attribute__((noipa)) static BottomOutSound* Delete(BottomOutSound* sound, const volatile BottomOutWord& cell) {
        return sound->Delete(cell);
    }
    __attribute__((noipa)) static void Land(BottomOutSound* sound,
        const volatile BottomOutWord& strength, volatile BottomOutWord& which) { sound->Land(strength, which); }
    __attribute__((noipa)) static void Start(BottomOutSound* sound, volatile BottomOutWord& cell) { sound->Start(cell); }
    __attribute__((noipa)) static void Update(BottomOutSound* sound, const volatile BottomOutWord& cell) { sound->Update(cell); }
};
unsigned BottomOutSound::TypeInfo() { return NFS_AT(data_008EFC70); }
unsigned BottomOutSound::TypeName() { return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFC74)); }
unsigned BottomOutType() { return BottomOutSound::TypeInfo(); }
unsigned BottomOutName() { return BottomOutSound::TypeName(); }
void* NFS_THISCALL Acquire_4de300(void* self) { return static_cast<BottomOutSound*>(self)->Acquire(); }
void NFS_THISCALL Release_4de310(void* self) { static_cast<BottomOutSound*>(self)->Release(); }
void NFS_THISCALL Detach_4de610(void* self) { static_cast<BottomOutSound*>(self)->Release(); }
void NFS_THISCALL Publish_4f0110(void* self) { static_cast<BottomOutSound*>(self)->Publish(); }
BottomOutSound* NFS_THISCALL Construct_4f69d0(void* self) { return static_cast<BottomOutSound*>(self)->Construct(); }
void NFS_THISCALL Destroy_4f6a30(void* self) { static_cast<BottomOutSound*>(self)->Destroy(); }
BottomOutSound* New_4f8670(unsigned end) { return BottomOutSound::Create(end); }
// Retain the actual strength and allocator-credit cells without copyback.
__attribute__((naked)) void NFS_THISCALL Land_4de370(
    [[maybe_unused]] void* self, [[maybe_unused]] float strength, [[maybe_unused]] unsigned which) {
    asm volatile("leal 4(%%esp), %%eax\n\tleal 8(%%esp), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 12(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
        : : [bridge] "i"(&BottomOutEntry::Land) : "memory");
}
__attribute__((naked)) void NFS_THISCALL Start_4de4f0(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned level) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&BottomOutEntry::Start) : "memory");
}
__attribute__((naked)) void NFS_THISCALL Update_4de670(
    [[maybe_unused]] void* self, [[maybe_unused]] float elapsed) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&BottomOutEntry::Update) : "memory");
}
__attribute__((naked)) BottomOutSound* NFS_THISCALL Delete_4f86c0(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&BottomOutEntry::Delete) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004de2e0, nfs::audio::BottomOutType);
NFS_DIAGNOSTIC_CODE(0x004de2e0, nfs::audio::BottomOutType);
NFS_BIND_CODE(0x004de2f0, nfs::audio::BottomOutName);
NFS_DIAGNOSTIC_CODE(0x004de2f0, nfs::audio::BottomOutName);
NFS_BIND_CODE(0x004de300, nfs::audio::Acquire_4de300);
NFS_DIAGNOSTIC_CODE(0x004de300, nfs::audio::Acquire_4de300);
NFS_BIND_CODE(0x004de310, nfs::audio::Release_4de310);
NFS_DIAGNOSTIC_CODE(0x004de310, nfs::audio::Release_4de310);
NFS_BIND_CODE(0x004de370, nfs::audio::Land_4de370);
NFS_DIAGNOSTIC_CODE(0x004de370, nfs::audio::Land_4de370);
NFS_BIND_CODE(0x004de4f0, nfs::audio::Start_4de4f0);
NFS_DIAGNOSTIC_CODE(0x004de4f0, nfs::audio::Start_4de4f0);
NFS_BIND_CODE(0x004de610, nfs::audio::Detach_4de610);
NFS_DIAGNOSTIC_CODE(0x004de610, nfs::audio::Detach_4de610);
NFS_BIND_CODE(0x004de670, nfs::audio::Update_4de670);
NFS_DIAGNOSTIC_CODE(0x004de670, nfs::audio::Update_4de670);
NFS_BIND_CODE(0x004f0110, nfs::audio::Publish_4f0110);
NFS_DIAGNOSTIC_CODE(0x004f0110, nfs::audio::Publish_4f0110);
NFS_BIND_CODE(0x004f69d0, nfs::audio::Construct_4f69d0);
NFS_DIAGNOSTIC_CODE(0x004f69d0, nfs::audio::Construct_4f69d0);
NFS_BIND_CODE(0x004f6a30, nfs::audio::Destroy_4f6a30);
NFS_DIAGNOSTIC_CODE(0x004f6a30, nfs::audio::Destroy_4f6a30);
NFS_BIND_CODE(0x004f8670, nfs::audio::New_4f8670);
NFS_DIAGNOSTIC_CODE(0x004f8670, nfs::audio::New_4f8670);
NFS_BIND_CODE(0x004f86c0, nfs::audio::Delete_4f86c0);
NFS_DIAGNOSTIC_CODE(0x004f86c0, nfs::audio::Delete_4f86c0);
