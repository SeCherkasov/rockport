#include "game/sim/player/local_player.h"
#include "game/sim/entity.h"

#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::sim {
// Local and scheduled local player controls share this AL-only default.
__attribute__((naked, noipa)) bool NFS_THISCALL LocalPlayerDefaultControlSlot2(PlayerControls*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

void NFS_THISCALL UpdateZoneNotice_6ee360(void* self) {
    static_cast<LocalPlayer*>(self)->UpdateZoneNotice();
}
struct LocalPlayerEntries {
    static void UpdateHud(LocalPlayer* player, const volatile unsigned* dt) {
        player->UpdateHudArgument(*dt);
    }
    static void Hud(void* face, volatile unsigned* type) {
        LocalPlayer::FromInterface(face, 0x4c).SetHudArgument(*type);
    }
    static void Set(LocalPlayer* player, volatile unsigned* on) {
        player->SetGameBreakerArgument(*on);
    }
    static void Reset(void* face, volatile unsigned* full) {
        LocalPlayer::FromInterface(face, 0x4c).ResetGameBreakerArgument(*full);
    }
    static void Advance(LocalPlayer* player, const volatile float* fall,
                        const volatile float* rise) {
        player->AdvanceGameBreakerArguments(*fall, *rise);
    }
    static bool Task(void* face, volatile unsigned* task, const volatile float* dt) {
        return LocalPlayer::FromInterface(face, 8).OnTaskArguments(*task, *dt);
    }
};
__attribute__((naked)) void NFS_THISCALL UpdateHud_6f13f0(void*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&LocalPlayerEntries::UpdateHud));
}
void NFS_THISCALL DriveFeedback_6ee490(void* self) {
    static_cast<LocalPlayer*>(self)->UpdateForceFeedback();
}
void* NFS_THISCALL LocalPlayer_GetSettings(const void* self) {
    return LocalPlayer::FromInterface(const_cast<void*>(self), 0x4c).GetSettings();
}
__attribute__((naked)) void NFS_THISCALL LocalPlayer_SetGameBreaker(void*, unsigned char) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&LocalPlayerEntries::Set));
}
// Native publishes only AL; the untouched upper EAX is not a boolean word.
__attribute__((naked)) unsigned NFS_THISCALL IsClear_6e9b10(void*) {
    asm volatile("cmpb $0,0x34(%ecx)\n\tsete %al\n\tret");
}
__attribute__((naked)) void NFS_THISCALL LocalPlayer_ResetGameBreaker(void*, unsigned char) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&LocalPlayerEntries::Reset));
}
bool NFS_THISCALL LocalPlayer_CanDoGameBreaker(void* self) {
    return static_cast<LocalPlayer*>(self)->CanDoGameBreaker();
}
bool NFS_THISCALL LocalPlayer_ToggleGameBreaker(void* self) {
    return LocalPlayer::FromInterface(self, 0x4c).ToggleGameBreaker();
}
__attribute__((naked)) void NFS_THISCALL LocalPlayer_DoGameBreaker(void*, float, float) {
    asm volatile("lea 8(%%esp),%%eax\n\tpush %%eax\n\t"
                 "lea 8(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $12,%%esp\n\tret $8"
                 :: "i"(&LocalPlayerEntries::Advance));
}
namespace {
bool NFS_THISCALL ForceFeedbackGate(void* self) {
    return static_cast<LocalPlayer*>(self)->CanDoForceFeedback();
}
}
NFS_KEEP_ECX_THISCALL_R(0, bool, LocalPlayer_CanDoFFB,
                       (void* self), ForceFeedbackGate)
__attribute__((naked)) bool NFS_THISCALL LocalPlayer_OnTask(void*, unsigned, float) {
    asm volatile("lea 8(%%esp),%%eax\n\tpush %%eax\n\t"
                 "lea 8(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $12,%%esp\n\tret $8"
                 :: "i"(&LocalPlayerEntries::Task));
}
void NFS_THISCALL LocalPlayer_SetControllerPort(void* self, int port) {
    LocalPlayer::FromInterface(self, 0x4c).SetControllerPort(port);
}
void NFS_THISCALL LocalPlayer_OnCollision(void* self, void* info) {
    LocalPlayer::FromInterface(self, 0x54).OnCollision(info);
}
void NFS_THISCALL LocalPlayer_OnDetached(void* self, void* object) {
    LocalPlayer::FromInterface(self, 0x38).OnDetached(object);
}
void NFS_THISCALL LocalPlayer_OnAttached(void* self, void* object) {
    LocalPlayer::FromInterface(self, 0x38).OnAttached(object);
}

__attribute__((noipa))
void* NFS_THISCALL ReadLocalPlayerSimable(const EntityInterface* face) {
    static_assert(offsetof(LocalPlayer, heldEntity) - offsetof(LocalPlayer, entityTable) == 0x18);
    const auto* player = reinterpret_cast<const LocalPlayer*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(LocalPlayer, entityTable));
    return player->heldEntity;
}
}  // namespace nfs::sim
namespace nfs::ai {
__attribute__((naked)) void NFS_THISCALL SetHud_6e99c0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&sim::LocalPlayerEntries::Hud));
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x006e99a0, nfs::sim::LocalPlayer_GetSettings);
NFS_DIAGNOSTIC_CODE(0x006e99a0, nfs::sim::LocalPlayer_GetSettings);
NFS_BIND_CODE(0x006e99c0, nfs::ai::SetHud_6e99c0);
NFS_DIAGNOSTIC_CODE(0x006e99c0, nfs::ai::SetHud_6e99c0);
NFS_BIND_CODE(0x006e9aa0, nfs::sim::LocalPlayer_SetGameBreaker);
NFS_DIAGNOSTIC_CODE(0x006e9aa0, nfs::sim::LocalPlayer_SetGameBreaker);
NFS_BIND_CODE(0x006e9b10, nfs::sim::IsClear_6e9b10);
NFS_DIAGNOSTIC_CODE(0x006e9b10, nfs::sim::IsClear_6e9b10);
NFS_BIND_CODE(0x006e9b20, nfs::sim::LocalPlayer_ResetGameBreaker);
NFS_DIAGNOSTIC_CODE(0x006e9b20, nfs::sim::LocalPlayer_ResetGameBreaker);
NFS_BIND_CODE(0x006edc90, nfs::sim::LocalPlayer_CanDoGameBreaker);
NFS_DIAGNOSTIC_CODE(0x006edc90, nfs::sim::LocalPlayer_CanDoGameBreaker);
NFS_BIND_CODE(0x006edd10, nfs::sim::LocalPlayer_ToggleGameBreaker);
NFS_DIAGNOSTIC_CODE(0x006edd10, nfs::sim::LocalPlayer_ToggleGameBreaker);
NFS_BIND_CODE(0x006edd60, nfs::sim::LocalPlayer_DoGameBreaker);
NFS_DIAGNOSTIC_CODE(0x006edd60, nfs::sim::LocalPlayer_DoGameBreaker);
NFS_BIND_CODE(0x006ee400, nfs::sim::LocalPlayer_CanDoFFB);
NFS_DIAGNOSTIC_CODE(0x006ee400, nfs::sim::LocalPlayer_CanDoFFB);
NFS_BIND_CODE(0x006f2270, nfs::sim::LocalPlayer_OnTask);
NFS_DIAGNOSTIC_CODE(0x006f2270, nfs::sim::LocalPlayer_OnTask);
NFS_BIND_CODE(0x006f22e0, nfs::sim::LocalPlayer_SetControllerPort);
NFS_DIAGNOSTIC_CODE(0x006f22e0, nfs::sim::LocalPlayer_SetControllerPort);
NFS_BIND_CODE(0x006f2370, nfs::sim::LocalPlayer_OnCollision);
NFS_DIAGNOSTIC_CODE(0x006f2370, nfs::sim::LocalPlayer_OnCollision);
NFS_BIND_CODE(0x006f8200, nfs::sim::LocalPlayer_OnDetached);
NFS_DIAGNOSTIC_CODE(0x006f8200, nfs::sim::LocalPlayer_OnDetached);
NFS_BIND_CODE(0x006fbf20, nfs::sim::LocalPlayer_OnAttached);
NFS_DIAGNOSTIC_CODE(0x006fbf20, nfs::sim::LocalPlayer_OnAttached);

NFS_BIND_CODE(0x006f13f0, nfs::sim::UpdateHud_6f13f0);
NFS_DIAGNOSTIC_CODE(0x006f13f0, nfs::sim::UpdateHud_6f13f0);
NFS_BIND_CODE(0x006ee490, nfs::sim::DriveFeedback_6ee490);
NFS_DIAGNOSTIC_CODE(0x006ee490, nfs::sim::DriveFeedback_6ee490);
NFS_BIND_CODE(0x006ee360, nfs::sim::UpdateZoneNotice_6ee360);
NFS_DIAGNOSTIC_CODE(0x006ee360, nfs::sim::UpdateZoneNotice_6ee360);

NFS_BIND_CODE(0x006f8f30, nfs::sim::ReadLocalPlayerSimable);
NFS_DIAGNOSTIC_CODE(0x006f8f30, nfs::sim::ReadLocalPlayerSimable);

NFS_BIND_CODE(0x006f8f40, nfs::sim::LocalPlayerDefaultControlSlot2);
NFS_DIAGNOSTIC_CODE(0x006f8f40, nfs::sim::LocalPlayerDefaultControlSlot2);
