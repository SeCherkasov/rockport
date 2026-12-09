#include "game/race/events/event_timer.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/hook.h"
#include "core/original.h"

#include <cstring>

namespace nfs::race {

void* NFS_THISCALL ConstructDefaults_5e5040(void* self) {
    static_cast<EventTimer*>(self)->Initialize();
    return self;
}

void NFS_THISCALL Update_5ddf50(void* self, float step) {
    static_cast<EventTimer*>(self)->Update(step);
}

unsigned NFS_THISCALL GManager_ResetTimers(void* self) {
    static_cast<attrib::GameplayManager*>(self)->ResetTimers();
    return 0;
}

void NFS_THISCALL UpdateTimers_5e4c10(void* self, unsigned stepBits) {
    float step;
    std::memcpy(&step, &stepBits, sizeof(step));
    static_cast<attrib::GameplayManager*>(self)->UpdateTimers(step);
}

void NFS_THISCALL LoadTimerInfo_5e4c90(void* self, void* source, unsigned count) {
    if (count == 0) {
        return;
    }
    static_cast<attrib::GameplayManager*>(self)->LoadTimers(
        static_cast<const SavedEventTimer*>(source), count);
}

unsigned NFS_THISCALL CopyEightRecords_5e4c40(void* self, void* destination) {
    return static_cast<attrib::GameplayManager*>(self)->SaveTimers(
        static_cast<SavedEventTimer*>(destination));
}

bool NFS_THISCALL SetTimer_5e4a40(void* self, const char* name, unsigned value) {
    return static_cast<attrib::GameplayManager*>(self)->SetTimer(name, value);
}

unsigned NFS_THISCALL KillTimer_5e4ad0(void* self, const char* name) {
    return static_cast<attrib::GameplayManager*>(self)->KillTimer(name);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e5040, nfs::race::ConstructDefaults_5e5040);
NFS_DIAGNOSTIC_CODE(0x005e5040, nfs::race::ConstructDefaults_5e5040);
NFS_BIND_CODE(0x005ddf50, nfs::race::Update_5ddf50);
NFS_DIAGNOSTIC_CODE(0x005ddf50, nfs::race::Update_5ddf50);
NFS_BIND_CODE(0x005e4b10, nfs::race::GManager_ResetTimers);
NFS_DIAGNOSTIC_CODE(0x005e4b10, nfs::race::GManager_ResetTimers);
NFS_BIND_CODE(0x005e4c10, nfs::race::UpdateTimers_5e4c10);
NFS_DIAGNOSTIC_CODE(0x005e4c10, nfs::race::UpdateTimers_5e4c10);
NFS_BIND_CODE(0x005e4c90, nfs::race::LoadTimerInfo_5e4c90);
NFS_DIAGNOSTIC_CODE(0x005e4c90, nfs::race::LoadTimerInfo_5e4c90);
NFS_BIND_CODE(0x005e4c40, nfs::race::CopyEightRecords_5e4c40);
NFS_DIAGNOSTIC_CODE(0x005e4c40, nfs::race::CopyEightRecords_5e4c40);
NFS_BIND_CODE(0x005e4a40, nfs::race::SetTimer_5e4a40);
NFS_DIAGNOSTIC_CODE(0x005e4a40, nfs::race::SetTimer_5e4a40);
NFS_BIND_CODE(0x005e4ad0, nfs::race::KillTimer_5e4ad0);
NFS_DIAGNOSTIC_CODE(0x005e4ad0, nfs::race::KillTimer_5e4ad0);
