#include "game/audio/banks/stream_bank.h"
#include "core/hook.h"

namespace nfs::audio {
void* NFS_THISCALL ConstructStreamBank_4f5ce0(void* self) {
    return static_cast<StreamBank*>(self)->Construct();
}
void NFS_THISCALL DestructStreamBank_4f5d60(void* self) {
    static_cast<StreamBank*>(self)->Destroy();
}
void* DeleteStreamBankArguments(StreamBank* self, const volatile unsigned* flags) {
    return self->Delete(*flags);
}
__attribute__((naked, noipa))
void* NFS_THISCALL DeleteStreamBank_4f7ea0(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeleteStreamBankArguments) : "memory");
}
void NFS_THISCALL BindStreamRecord_4dc5a0(void* self, void* record) {
    static_cast<StreamBank*>(self)->BindRecord(record);
}
void NFS_THISCALL StartStreamBank_4dc650(void* self) {
    static_cast<StreamBank*>(self)->Start();
}
void NFS_THISCALL AcquireStreamNodes_4ee1c0(void* self) {
    static_cast<StreamBank*>(self)->AcquireNodes();
}
void NFS_THISCALL PublishStreamParameters_4ee3e0(void* self) {
    static_cast<StreamBank*>(self)->PublishParameters();
}
}

NFS_BIND_CODE(0x004f5ce0, nfs::audio::ConstructStreamBank_4f5ce0);
NFS_DIAGNOSTIC_CODE(0x004f5ce0, nfs::audio::ConstructStreamBank_4f5ce0);
NFS_BIND_CODE(0x004f5d60, nfs::audio::DestructStreamBank_4f5d60);
NFS_DIAGNOSTIC_CODE(0x004f5d60, nfs::audio::DestructStreamBank_4f5d60);
NFS_BIND_CODE(0x004f7ea0, nfs::audio::DeleteStreamBank_4f7ea0);
NFS_DIAGNOSTIC_CODE(0x004f7ea0, nfs::audio::DeleteStreamBank_4f7ea0);
NFS_BIND_CODE(0x004dc5a0, nfs::audio::BindStreamRecord_4dc5a0);
NFS_DIAGNOSTIC_CODE(0x004dc5a0, nfs::audio::BindStreamRecord_4dc5a0);
NFS_BIND_CODE(0x004dc650, nfs::audio::StartStreamBank_4dc650);
NFS_DIAGNOSTIC_CODE(0x004dc650, nfs::audio::StartStreamBank_4dc650);
NFS_BIND_CODE(0x004ee1c0, nfs::audio::AcquireStreamNodes_4ee1c0);
NFS_DIAGNOSTIC_CODE(0x004ee1c0, nfs::audio::AcquireStreamNodes_4ee1c0);
NFS_BIND_CODE(0x004ee3e0, nfs::audio::PublishStreamParameters_4ee3e0);
NFS_DIAGNOSTIC_CODE(0x004ee3e0, nfs::audio::PublishStreamParameters_4ee3e0);
