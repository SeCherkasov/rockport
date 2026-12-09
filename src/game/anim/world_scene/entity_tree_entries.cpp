#include "game/anim/world_scene/entity_tree.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct EntityTreeEntries {
    static void SetTime(CWorldAnimEntityTree* tree, const volatile unsigned& word) { tree->SetTimeArgument(word); }
    static CWorldAnimEntityTree* Delete(CWorldAnimEntityTree* tree, const volatile unsigned& flags) { return tree->DeleteArgument(flags); }
};
void* NFS_THISCALL Construct_44f6e0(void* self) { return static_cast<CWorldAnimEntityTree*>(self)->Initialize(); }
void NFS_THISCALL Destroy_44e120(void* self) { static_cast<CWorldAnimEntityTree*>(self)->Destroy(); }
void NFS_THISCALL Pause_44a260(void* self) { static_cast<CWorldAnimEntityTree*>(self)->Pause(); }
void NFS_THISCALL Play_44a2b0(void* self) { static_cast<CWorldAnimEntityTree*>(self)->Play(); }
void NFS_THISCALL Stop_44a300(void* self) { static_cast<CWorldAnimEntityTree*>(self)->Stop(); }
__attribute__((naked)) void NFS_THISCALL SetTime_44a230(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\tadd $8,%%esp\n\tret $4" :: "i"(&EntityTreeEntries::SetTime));
}
__attribute__((naked)) CWorldAnimEntityTree* NFS_THISCALL EntityTree_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\tadd $8,%%esp\n\tret $4" :: "i"(&EntityTreeEntries::Delete));
}
}  // namespace nfs::anim
NFS_BIND_CODE(0x0044f6e0, nfs::anim::Construct_44f6e0);
NFS_DIAGNOSTIC_CODE(0x0044f6e0, nfs::anim::Construct_44f6e0);
NFS_BIND_CODE(0x0044e120, nfs::anim::Destroy_44e120);
NFS_DIAGNOSTIC_CODE(0x0044e120, nfs::anim::Destroy_44e120);
NFS_BIND_CODE(0x0044f700, nfs::anim::EntityTree_Delete);
NFS_DIAGNOSTIC_CODE(0x0044f700, nfs::anim::EntityTree_Delete);
NFS_BIND_CODE(0x0044a230, nfs::anim::SetTime_44a230);
NFS_DIAGNOSTIC_CODE(0x0044a230, nfs::anim::SetTime_44a230);
NFS_BIND_CODE(0x0044a260, nfs::anim::Pause_44a260);
NFS_DIAGNOSTIC_CODE(0x0044a260, nfs::anim::Pause_44a260);
NFS_BIND_CODE(0x0044a2b0, nfs::anim::Play_44a2b0);
NFS_DIAGNOSTIC_CODE(0x0044a2b0, nfs::anim::Play_44a2b0);
NFS_BIND_CODE(0x0044a300, nfs::anim::Stop_44a300);
NFS_DIAGNOSTIC_CODE(0x0044a300, nfs::anim::Stop_44a300);
