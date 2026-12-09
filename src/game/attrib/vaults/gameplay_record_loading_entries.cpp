#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_records.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::race {

// 0x005DDBD0 alone needs the object back in ecx. Its caller at 0x005F8387 sets
// `mov ecx,ebp` once and then makes two calls off it -- 0x005DDBD0 at
// 0x005F8389 and 0x005DDCB0 at 0x005F83A0 -- because neither original writes
// ecx at all. Found by `make regs`.
void NFS_THISCALL UpdateMatchingRecords_5ddbd0Body(void* self,
                                                   const char* records,
                                                   unsigned count) {
    attrib::GameplayManager::LoadMilestones(
        static_cast<attrib::GameplayManager*>(self),
        reinterpret_cast<const attrib::MilestoneRecord*>(records), count);
}

NFS_KEEP_ECX_THISCALL_R(2, void, GManager_LoadMilestones,
                        (void*, const char*, unsigned),
                        UpdateMatchingRecords_5ddbd0Body)

template <unsigned Held, unsigned Table>
void NFS_THISCALL UpdateMatchingRecords(void* self, const char* records,
                                        unsigned count);

template <>
void NFS_THISCALL UpdateMatchingRecords<0xac, 0xb0>(void* self,
                                                   const char* records,
                                                   unsigned count) {
    attrib::GameplayManager::LoadSpeedTraps(
        static_cast<attrib::GameplayManager*>(self),
        reinterpret_cast<const attrib::SpeedTrapRecord*>(records), count);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005ddbd0, nfs::race::GManager_LoadMilestones);
NFS_DIAGNOSTIC_CODE(0x005ddbd0, nfs::race::GManager_LoadMilestones);
NFS_BIND_CODE(0x005ddcb0, (nfs::race::UpdateMatchingRecords<0xac, 0xb0>));
NFS_DIAGNOSTIC_CODE(0x005ddcb0, (nfs::race::UpdateMatchingRecords<0xac, 0xb0>));
