#include "game/anim/controllers/character_controller.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::anim {
struct ControllerEntries {
    static int Acquire(CAnimCtrl* self, const volatile unsigned* words) { return self->AcquireChannelArguments(words); }
    static int Advance(CAnimCtrl* self, volatile unsigned* word) { return self->AdvanceArgument(*word); }
    static void Pose(CAnimCtrl* self, const volatile unsigned* words) { self->PoseAtArguments(words); }
};
static void* Initialize(CAnimCtrl* self) { return self->Initialize(); }
__attribute__((naked)) void* NFS_THISCALL CAnimCtrl_CAnimCtrl(void*) {
    asm volatile("push %%edx; push %%ecx; call %P0; add $4,%%esp; pop %%edx; xor %%ecx,%%ecx; ret" :: "i"(&Initialize));
}
void NFS_THISCALL Destroy_44de20(void* self) { static_cast<CAnimCtrl*>(self)->Destroy(); }
void NFS_THISCALL Purge_44c580(void* self) { static_cast<CAnimCtrl*>(self)->Purge(); }
void NFS_THISCALL CAnimCtrl_Cleanup(void* self) { static_cast<CAnimCtrl*>(self)->Cleanup(); }
__attribute__((naked)) int NFS_THISCALL CAnimCtrl_Acquire(void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8" :: "i"(&ControllerEntries::Acquire));
}
__attribute__((naked)) int NFS_THISCALL CAnimCtrl_AdvanceAnimTime(void*, float) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4" :: "i"(&ControllerEntries::Advance));
}
static int Pose(CAnimCtrl* self, unsigned force) { return self->UpdatePose(force); }
__attribute__((naked)) int NFS_THISCALL UpdateAnimPose_445fa0(void*, unsigned char) {
    asm volatile("push %%ecx; movzbl 8(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; pop %%ecx; ret $4" :: "i"(&Pose));
}
__attribute__((naked)) void NFS_THISCALL PoseAt_446080(void*, unsigned, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8" :: "i"(&ControllerEntries::Pose));
}
}  // namespace nfs::anim
NFS_BIND_CODE(0x0044c520, nfs::anim::CAnimCtrl_CAnimCtrl);
NFS_DIAGNOSTIC_CODE(0x0044c520, nfs::anim::CAnimCtrl_CAnimCtrl);
NFS_BIND_CODE(0x0044de20, nfs::anim::Destroy_44de20);
NFS_DIAGNOSTIC_CODE(0x0044de20, nfs::anim::Destroy_44de20);
NFS_BIND_CODE(0x0044c580, nfs::anim::Purge_44c580);
NFS_DIAGNOSTIC_CODE(0x0044c580, nfs::anim::Purge_44c580);
NFS_BIND_CODE(0x004493f0, nfs::anim::CAnimCtrl_Cleanup);
NFS_DIAGNOSTIC_CODE(0x004493f0, nfs::anim::CAnimCtrl_Cleanup);
NFS_BIND_CODE(0x00449450, nfs::anim::CAnimCtrl_Acquire);
NFS_DIAGNOSTIC_CODE(0x00449450, nfs::anim::CAnimCtrl_Acquire);
NFS_BIND_CODE(0x004494d0, nfs::anim::CAnimCtrl_AdvanceAnimTime);
NFS_DIAGNOSTIC_CODE(0x004494d0, nfs::anim::CAnimCtrl_AdvanceAnimTime);
NFS_BIND_CODE(0x00445fa0, nfs::anim::UpdateAnimPose_445fa0);
NFS_DIAGNOSTIC_CODE(0x00445fa0, nfs::anim::UpdateAnimPose_445fa0);
NFS_BIND_CODE(0x00446080, nfs::anim::PoseAt_446080);
NFS_DIAGNOSTIC_CODE(0x00446080, nfs::anim::PoseAt_446080);
