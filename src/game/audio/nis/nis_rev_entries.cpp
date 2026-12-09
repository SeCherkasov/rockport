#include "game/audio/nis/nis_rev_manager.h"
#include "core/hook.h"

namespace nfs::audio {
void* NFS_THISCALL ConstructNISRevs_4b43f0(void* self) {
    return static_cast<NISRevManager*>(self)->Construct();
}
void NFS_THISCALL DestroyNISRevs_4b4430(void* self) {
    static_cast<NISRevManager*>(self)->Destroy();
}
void* DeleteNISRevArguments(NISRevManager* self, const volatile unsigned* flags) {
    return self->Delete(*flags);
}
__attribute__((naked, noipa)) void* NFS_THISCALL DeleteNISRevs_4bcb10(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeleteNISRevArguments) : "memory");
}
void OpenNISRevArguments(NISRevManager* self, const volatile unsigned* key) {
    self->Open(*key);
}
__attribute__((naked, noipa)) void NFS_THISCALL OpenNISRevs_4b4470(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&OpenNISRevArguments) : "memory");
}
void NFS_THISCALL CloseNISRevs_4b45c0(void* self) {
    static_cast<NISRevManager*>(self)->Close();
}
void NFS_THISCALL NISRevManager::Start321RevingEntry(NISRevManager* self) {
    static_cast<NISRevManager*>(self)->Start321Reving();
}
void NFS_THISCALL UpdateNISRevs_4c5770(void* self, unsigned word) {
    static_cast<NISRevManager*>(self)->Update(word);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004b43f0, nfs::audio::ConstructNISRevs_4b43f0);
NFS_DIAGNOSTIC_CODE(0x004b43f0, nfs::audio::ConstructNISRevs_4b43f0);
NFS_BIND_CODE(0x004b4430, nfs::audio::DestroyNISRevs_4b4430);
NFS_DIAGNOSTIC_CODE(0x004b4430, nfs::audio::DestroyNISRevs_4b4430);
NFS_BIND_CODE(0x004b4470, nfs::audio::OpenNISRevs_4b4470);
NFS_DIAGNOSTIC_CODE(0x004b4470, nfs::audio::OpenNISRevs_4b4470);
NFS_BIND_CODE(0x004b45c0, nfs::audio::CloseNISRevs_4b45c0);
NFS_DIAGNOSTIC_CODE(0x004b45c0, nfs::audio::CloseNISRevs_4b45c0);
NFS_BIND_CODE(0x004bcb10, nfs::audio::DeleteNISRevs_4bcb10);
NFS_DIAGNOSTIC_CODE(0x004bcb10, nfs::audio::DeleteNISRevs_4bcb10);
NFS_BIND_CODE(0x004bcb40, nfs::audio::NISRevManager::Start321RevingEntry);
NFS_DIAGNOSTIC_CODE(0x004bcb40, nfs::audio::NISRevManager::Start321RevingEntry);
NFS_BIND_CODE(0x004c5770, nfs::audio::UpdateNISRevs_4c5770);
NFS_DIAGNOSTIC_CODE(0x004c5770, nfs::audio::UpdateNISRevs_4c5770);
