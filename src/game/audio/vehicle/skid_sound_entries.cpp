#include "game/audio/vehicle/skid_sound.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
struct SkidEntry {
    __attribute__((noipa)) static SkidSound* Delete(
        SkidSound* self, const volatile unsigned& flags) { return self->Delete(flags); }
    __attribute__((noipa)) static void Attach(SkidSound* self, volatile unsigned& cell,
        SkidSound::AttachmentTail& tail) { self->Attach(cell, tail); }
};
unsigned SkidSound::TypeInfo() { return NFS_AT(data_008EFADC); }
unsigned SkidSound::TypeName() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFAE0));
}
unsigned SkidSound::KindAt(unsigned index) {
    if (index == 0) return 1;
    if (index == 1) return 0xb;
    if (index == 2) return 0xc;
    return 0xffffffffu;
}
unsigned NFS_STDCALL SkidKindAt(unsigned index) { return SkidSound::KindAt(index); }
__attribute__((naked, noipa)) void NFS_THISCALL Attach_4dbcf0(void*, void*) {
    asm volatile("subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "leal 12(%%esp), %%eax\n\tleal (%%esp), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[entry]\n\t"
        "movl 12(%%esp), %%ecx\n\tmovl 16(%%esp), %%eax\n\t"
        "addl $20, %%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "testl %%eax, %%eax\n\tjz 1f\n\tjmp *%%eax\n\t1: ret $4"
        : : [entry] "i"(&SkidEntry::Attach) : "memory");
}
__attribute__((naked, noipa)) SkidSound* NFS_THISCALL Delete_4f7d60(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[entry]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [entry] "i"(&SkidEntry::Delete) : "memory");
}
void NFS_THISCALL RebuildNode_4dbdb0(void* self) { static_cast<SkidSound*>(self)->Play(); }
void NFS_THISCALL Release_4e68b0(void* self) { static_cast<SkidSound*>(self)->Stop(); }
void NFS_THISCALL Clamp_4e68e0(void* self) { static_cast<SkidSound*>(self)->Publish(); }
void NFS_THISCALL CARSFX_Skids_ProcessUpdate(void* self) { static_cast<SkidSound*>(self)->Update(); }
void NFS_THISCALL ResetSkidRecord_4dbf20(void* self) { static_cast<SkidSound*>(self)->Reset(); }
void NFS_THISCALL Destruct_4f5a80(void* self) { static_cast<SkidSound*>(self)->Destroy(); }
SkidSound* New_4f7cf0(unsigned end) { return SkidSound::Create(end); }
}  // namespace nfs::audio
namespace nfs::sweep26 {
void* NFS_THISCALL Construct_4f5a40(void* self) { return static_cast<nfs::audio::SkidSound*>(self)->Construct(); }
}
NFS_BIND_CODE(0x004dbc70, nfs::audio::SkidSound::TypeInfo);
NFS_DIAGNOSTIC_CODE(0x004dbc70, nfs::audio::SkidSound::TypeInfo);
NFS_BIND_CODE(0x004dbc80, nfs::audio::SkidSound::TypeName);
NFS_DIAGNOSTIC_CODE(0x004dbc80, nfs::audio::SkidSound::TypeName);
NFS_BIND_CODE(0x004dbcc0, nfs::audio::SkidKindAt);
NFS_DIAGNOSTIC_CODE(0x004dbcc0, nfs::audio::SkidKindAt);
NFS_BIND_CODE(0x004dbcf0, nfs::audio::Attach_4dbcf0);
NFS_DIAGNOSTIC_CODE(0x004dbcf0, nfs::audio::Attach_4dbcf0);
NFS_BIND_CODE(0x004dbdb0, nfs::audio::RebuildNode_4dbdb0);
NFS_DIAGNOSTIC_CODE(0x004dbdb0, nfs::audio::RebuildNode_4dbdb0);
NFS_BIND_CODE(0x004dbf20, nfs::audio::ResetSkidRecord_4dbf20);
NFS_DIAGNOSTIC_CODE(0x004dbf20, nfs::audio::ResetSkidRecord_4dbf20);
NFS_BIND_CODE(0x004e68b0, nfs::audio::Release_4e68b0);
NFS_DIAGNOSTIC_CODE(0x004e68b0, nfs::audio::Release_4e68b0);
NFS_BIND_CODE(0x004e68e0, nfs::audio::Clamp_4e68e0);
NFS_DIAGNOSTIC_CODE(0x004e68e0, nfs::audio::Clamp_4e68e0);
NFS_BIND_CODE(0x004ed9b0, nfs::audio::CARSFX_Skids_ProcessUpdate);
NFS_DIAGNOSTIC_CODE(0x004ed9b0, nfs::audio::CARSFX_Skids_ProcessUpdate);
NFS_BIND_CODE(0x004f5a40, nfs::sweep26::Construct_4f5a40);
NFS_DIAGNOSTIC_CODE(0x004f5a40, nfs::sweep26::Construct_4f5a40);
NFS_BIND_CODE(0x004f5a80, nfs::audio::Destruct_4f5a80);
NFS_DIAGNOSTIC_CODE(0x004f5a80, nfs::audio::Destruct_4f5a80);
NFS_BIND_CODE(0x004f7cf0, nfs::audio::New_4f7cf0);
NFS_DIAGNOSTIC_CODE(0x004f7cf0, nfs::audio::New_4f7cf0);
NFS_BIND_CODE(0x004f7d60, nfs::audio::Delete_4f7d60);
NFS_DIAGNOSTIC_CODE(0x004f7d60, nfs::audio::Delete_4f7d60);
