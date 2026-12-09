#include "game/anim/controllers/world_controller.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::anim {
struct WorldControllerEntries {
    static int Acquire(CWorldAnimCtrl* self, const volatile unsigned* words) { return self->AcquireChannelArguments(words); }
    static int Advance(CWorldAnimCtrl* self, volatile unsigned* word) { return self->AdvanceArgument(*word); }
    static void Seek(CWorldAnimCtrl* self, volatile unsigned* word) { self->SeekArgument(*word); }
    static void Pose(CWorldAnimCtrl* self, const volatile unsigned* words) { self->PoseAtArguments(words); }
};
static void* Initialize(CWorldAnimCtrl* self) { return self->Initialize(); }
__attribute__((naked)) void* NFS_THISCALL CWorldAnimCtrl_CWorldAnimCtrl(void*) {
    asm volatile("push %%ecx; call %P0; add $4,%%esp; xor %%ecx,%%ecx; mov $0x3f800000,%%edx; ret" :: "i"(&Initialize));
}
void NFS_THISCALL Destroy_44d450(void* self) { static_cast<CWorldAnimCtrl*>(self)->Destroy(); }
void NFS_THISCALL Purge_44ba60(void* self) { static_cast<CWorldAnimCtrl*>(self)->Purge(); }
void NFS_THISCALL CWorldAnimCtrl_Cleanup(void* self) { static_cast<CWorldAnimCtrl*>(self)->Cleanup(); }
#define WORLD_ARGUMENT_ENTRY(result, name, arguments, helper, bytes) \
    __attribute__((naked)) result NFS_THISCALL name arguments { \
        asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $" #bytes :: "i"(&WorldControllerEntries::helper)); \
    }
WORLD_ARGUMENT_ENTRY(int, CWorldAnimCtrl_Acquire, (void*, unsigned, unsigned), Acquire, 8)
WORLD_ARGUMENT_ENTRY(int, StepAnimationCursor_44bb80, (void*, float), Advance, 4)
WORLD_ARGUMENT_ENTRY(void, SeekTo_44bab0, (void*, float), Seek, 4)
WORLD_ARGUMENT_ENTRY(void, PoseAt_4482b0, (void*, unsigned, void*), Pose, 8)
#undef WORLD_ARGUMENT_ENTRY
void NFS_THISCALL UpdatePose_4481a0(void* self) { static_cast<CWorldAnimCtrl*>(self)->BuildPose(); }
int NFS_THISCALL PushTransform_448210(void* self) { return static_cast<CWorldAnimCtrl*>(self)->UpdatePose(); }
}  // namespace nfs::anim
NFS_BIND_CODE(0x0044ba00, nfs::anim::CWorldAnimCtrl_CWorldAnimCtrl);
NFS_DIAGNOSTIC_CODE(0x0044ba00, nfs::anim::CWorldAnimCtrl_CWorldAnimCtrl);
NFS_BIND_CODE(0x0044ba60, nfs::anim::Purge_44ba60);
NFS_DIAGNOSTIC_CODE(0x0044ba60, nfs::anim::Purge_44ba60);
NFS_BIND_CODE(0x0044bab0, nfs::anim::SeekTo_44bab0);
NFS_DIAGNOSTIC_CODE(0x0044bab0, nfs::anim::SeekTo_44bab0);
NFS_BIND_CODE(0x00447db0, nfs::anim::CWorldAnimCtrl_Cleanup);
NFS_DIAGNOSTIC_CODE(0x00447db0, nfs::anim::CWorldAnimCtrl_Cleanup);
NFS_BIND_CODE(0x0044bb00, nfs::anim::CWorldAnimCtrl_Acquire);
NFS_DIAGNOSTIC_CODE(0x0044bb00, nfs::anim::CWorldAnimCtrl_Acquire);
NFS_BIND_CODE(0x0044bb80, nfs::anim::StepAnimationCursor_44bb80);
NFS_DIAGNOSTIC_CODE(0x0044bb80, nfs::anim::StepAnimationCursor_44bb80);
NFS_BIND_CODE(0x0044d450, nfs::anim::Destroy_44d450);
NFS_DIAGNOSTIC_CODE(0x0044d450, nfs::anim::Destroy_44d450);
NFS_BIND_CODE(0x004481a0, nfs::anim::UpdatePose_4481a0);
NFS_DIAGNOSTIC_CODE(0x004481a0, nfs::anim::UpdatePose_4481a0);
NFS_BIND_CODE(0x00448210, nfs::anim::PushTransform_448210);
NFS_DIAGNOSTIC_CODE(0x00448210, nfs::anim::PushTransform_448210);
NFS_BIND_CODE(0x004482b0, nfs::anim::PoseAt_4482b0);
NFS_DIAGNOSTIC_CODE(0x004482b0, nfs::anim::PoseAt_4482b0);
