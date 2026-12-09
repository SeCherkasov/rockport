#include "game/anim/directory/directory.h"
#include "game/anim/legacy/canimplayer.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"

namespace nfs::anim {
struct PlayerEntries {
    static CAnimScene* Find(CAnimPlayer* player, const volatile unsigned* words) { return player->FindSceneArgument(words[0]); }
    static int InProgress(CAnimPlayer* player, volatile unsigned* words) { return player->InProgressArgument(words[0]); }
    static bool Apply(CAnimPlayer* player, const volatile unsigned* words) { return player->ApplyArguments(words); }
    static bool Stop(CAnimPlayer* player, const volatile unsigned* words) { return player->StopArguments(words); }
    static unsigned Create(CAnimPlayer* player, const volatile unsigned* words) { return player->CreateArguments(words, false); }
    static unsigned CreateAndPlay(CAnimPlayer* player, const volatile unsigned* words) { return player->CreateArguments(words, true); }
    static unsigned Kill(CAnimPlayer* player, const volatile unsigned*) {
        return player->PrepareKill() ? CodeAddress(0x0044efc0u) : 0u;
    }
    static void Update(CAnimPlayer* player, const volatile unsigned* words) { player->UpdateArgument(words[0]); }
    static bool Unload(CAnimPlayer*, const volatile unsigned* words) { return CAnimPlayer::UnloadArgument(words[0]); }
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned Retire(CAnimPlayer* player, const volatile unsigned* words) { return player->RetireScenesArgument(*reinterpret_cast<const volatile unsigned char*>(words)); }
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned RetireWithUnused(CAnimPlayer* player, const volatile unsigned* words) { return Retire(player, words + 1); }
    __attribute__((noipa, force_align_arg_pointer))
    static CAnimPlayer* Delete(CAnimPlayer* player, const volatile unsigned* words) { return player->DeleteArgument(words[0]); }
};
#define PLAYER_ACTUAL_ENTRY(result, name, arguments, helper, cleanup) \
    __attribute__((naked)) result NFS_THISCALL name arguments { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t" \
                     "call %P0\n\tadd $8,%%esp\n\tret $" #cleanup \
                     :: "i"(&PlayerEntries::helper)); \
    }
PLAYER_ACTUAL_ENTRY(void*, FindByField_44a670, (void*, const void*), Find, 4)
PLAYER_ACTUAL_ENTRY(int, InProgress_44a950, (void*, unsigned), InProgress, 4)
PLAYER_ACTUAL_ENTRY(bool, ApplyToScene_44a750, (void*, const void*, unsigned), Apply, 8)
PLAYER_ACTUAL_ENTRY(bool, CAnimPlayer_Stop, (void*, const void*, unsigned), Stop, 8)
PLAYER_ACTUAL_ENTRY(void*, CreateByKey_450e30, (void*, const void*, unsigned, unsigned, unsigned), Create, 16)
PLAYER_ACTUAL_ENTRY(void*, CAnimPlayer_CreateAndPlayAnim, (void*, const void*, unsigned, unsigned, unsigned), CreateAndPlay, 16)

PLAYER_ACTUAL_ENTRY(void, CAnimPlayer_UpdateTime, (void*, float), Update, 4)
PLAYER_ACTUAL_ENTRY(bool, Unload_44cde0, (void*, unsigned), Unload, 4)
#undef PLAYER_ACTUAL_ENTRY
// New retirement boundaries preserve the physical caller cells across a
// realigning C++ helper; CFI describes each raw push for native unwinding.
#define PLAYER_RETIREMENT_ENTRY(result, name, arguments, helper, cleanup) \
    __attribute__((naked)) result NFS_THISCALL name arguments { \
        asm volatile("lea 4(%%esp),%%eax\n\t" \
                     "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "call %P0\n\tadd $8,%%esp\n\t" \
                     ".cfi_adjust_cfa_offset -8\n\tret $" #cleanup \
                     :: "i"(&PlayerEntries::helper)); \
    }
PLAYER_RETIREMENT_ENTRY(bool, SweepRequests_450a20, (void*, unsigned char), Retire, 4)
PLAYER_RETIREMENT_ENTRY(bool, SweepRequests_450b00, (void*, unsigned, unsigned char), RetireWithUnused, 8)
PLAYER_RETIREMENT_ENTRY(void*, DeletePlayer_4509b0, (void*, unsigned), Delete, 4)
#undef PLAYER_RETIREMENT_ENTRY
// Keep the original two physical argument cells at the directory tail call.
__attribute__((naked)) void NFS_THISCALL Kill_44fb40(void*, unsigned char, unsigned char) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
                 "mov %1,%%ecx\n\tjmp *%%eax\n\t1: ret $8"
                 :: "i"(&PlayerEntries::Kill), "i"(WorldAnimInstanceDirectory::SharedAddress()));
}
__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL DrainDelete_44c060(void* self) { return static_cast<AnimSceneRing*>(self)->Drain(); }
__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL Destroy_450660(void* self) { return static_cast<CAnimPlayer*>(self)->Destroy(); }
void* NFS_THISCALL Construct_44cc10(void* self) { return static_cast<CAnimPlayer*>(self)->Initialize(); }
unsigned NFS_THISCALL CAnimPlayer_GetWorldAnimScene(void* self) { return reinterpret_cast<unsigned>(static_cast<CAnimPlayer*>(self)->GetWorldAnimScene()); }
bool NFS_THISCALL AnyPlaying_44a700(void* self) { return static_cast<CAnimPlayer*>(self)->AnyPlaying(); }
void NFS_THISCALL DestroyScene_450700(void* self, unsigned key) { static_cast<CAnimPlayer*>(self)->DestroyScene(key); }
bool NFS_THISCALL Play_450770(void* self, unsigned key) { return static_cast<CAnimPlayer*>(self)->Play(key); }
void NFS_THISCALL InitWorldScene_44e3c0(void* self) { static_cast<CAnimPlayer*>(self)->InitializeWorldScene(); }
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044cc10, nfs::anim::Construct_44cc10);
NFS_DIAGNOSTIC_CODE(0x0044cc10, nfs::anim::Construct_44cc10);
NFS_BIND_CODE(0x0044a670, nfs::anim::FindByField_44a670);
NFS_DIAGNOSTIC_CODE(0x0044a670, nfs::anim::FindByField_44a670);
NFS_BIND_CODE(0x00447380, nfs::anim::CAnimPlayer_GetWorldAnimScene);
NFS_DIAGNOSTIC_CODE(0x00447380, nfs::anim::CAnimPlayer_GetWorldAnimScene);
NFS_BIND_CODE(0x0044a700, nfs::anim::AnyPlaying_44a700);
NFS_DIAGNOSTIC_CODE(0x0044a700, nfs::anim::AnyPlaying_44a700);
NFS_BIND_CODE(0x0044a950, nfs::anim::InProgress_44a950);
NFS_DIAGNOSTIC_CODE(0x0044a950, nfs::anim::InProgress_44a950);
NFS_BIND_CODE(0x0044a750, nfs::anim::ApplyToScene_44a750);
NFS_DIAGNOSTIC_CODE(0x0044a750, nfs::anim::ApplyToScene_44a750);
NFS_BIND_CODE(0x00450700, nfs::anim::DestroyScene_450700);
NFS_DIAGNOSTIC_CODE(0x00450700, nfs::anim::DestroyScene_450700);
NFS_BIND_CODE(0x00450770, nfs::anim::Play_450770);
NFS_DIAGNOSTIC_CODE(0x00450770, nfs::anim::Play_450770);
NFS_BIND_CODE(0x004509e0, nfs::anim::CAnimPlayer_Stop);
NFS_DIAGNOSTIC_CODE(0x004509e0, nfs::anim::CAnimPlayer_Stop);
NFS_BIND_CODE(0x00450e30, nfs::anim::CreateByKey_450e30);
NFS_DIAGNOSTIC_CODE(0x00450e30, nfs::anim::CreateByKey_450e30);
NFS_BIND_CODE(0x00450e70, nfs::anim::CAnimPlayer_CreateAndPlayAnim);
NFS_DIAGNOSTIC_CODE(0x00450e70, nfs::anim::CAnimPlayer_CreateAndPlayAnim);
NFS_BIND_CODE(0x0044e3c0, nfs::anim::InitWorldScene_44e3c0);
NFS_DIAGNOSTIC_CODE(0x0044e3c0, nfs::anim::InitWorldScene_44e3c0);
NFS_BIND_CODE(0x0044fb40, nfs::anim::Kill_44fb40);
NFS_DIAGNOSTIC_CODE(0x0044fb40, nfs::anim::Kill_44fb40);
NFS_BIND_CODE(0x0044ced0, nfs::anim::CAnimPlayer_UpdateTime);
NFS_DIAGNOSTIC_CODE(0x0044ced0, nfs::anim::CAnimPlayer_UpdateTime);
NFS_BIND_CODE(0x0044cde0, nfs::anim::Unload_44cde0);
NFS_DIAGNOSTIC_CODE(0x0044cde0, nfs::anim::Unload_44cde0);

NFS_BIND_CODE(0x0044c060, nfs::anim::DrainDelete_44c060);
NFS_DIAGNOSTIC_CODE(0x0044c060, nfs::anim::DrainDelete_44c060);

NFS_BIND_CODE(0x00450660, nfs::anim::Destroy_450660);
NFS_DIAGNOSTIC_CODE(0x00450660, nfs::anim::Destroy_450660);

NFS_BIND_CODE(0x004509b0, nfs::anim::DeletePlayer_4509b0);
NFS_DIAGNOSTIC_CODE(0x004509b0, nfs::anim::DeletePlayer_4509b0);

NFS_BIND_CODE(0x00450a20, nfs::anim::SweepRequests_450a20);
NFS_DIAGNOSTIC_CODE(0x00450a20, nfs::anim::SweepRequests_450a20);

NFS_BIND_CODE(0x00450b00, nfs::anim::SweepRequests_450b00);
NFS_DIAGNOSTIC_CODE(0x00450b00, nfs::anim::SweepRequests_450b00);

namespace nfs::anim {

__attribute__((naked, noipa)) void NFS_THISCALL
CAnimPlayer::BeginOnlinePause(CAnimPlayer*) { asm volatile("ret"); }

__attribute__((naked, noipa)) void NFS_THISCALL
CAnimPlayer::EndOnlinePause(CAnimPlayer*) { asm volatile("ret"); }

namespace {

__attribute__((naked, noipa)) void BeginWorldAnimationPause() {
    asm volatile("movl %[player],%%ecx\n\tjmp %c[entry]"
        :: [player] "i"(NFS_AT(worldAnimationPlayer)),
           [entry] "i"(&CAnimPlayer::BeginOnlinePause));
}

__attribute__((naked, noipa)) void EndWorldAnimationPause() {
    asm volatile("movl %[player],%%ecx\n\tjmp %c[entry]"
        :: [player] "i"(NFS_AT(worldAnimationPlayer)),
           [entry] "i"(&CAnimPlayer::EndOnlinePause));
}

}  // namespace
}  // namespace nfs::anim

NFS_BIND_CODE(0x00447340, nfs::anim::CAnimPlayer::BeginOnlinePause);
NFS_DIAGNOSTIC_CODE(0x00447340, nfs::anim::CAnimPlayer::BeginOnlinePause);
NFS_BIND_CODE(0x00447350, nfs::anim::CAnimPlayer::EndOnlinePause);
NFS_DIAGNOSTIC_CODE(0x00447350, nfs::anim::CAnimPlayer::EndOnlinePause);
NFS_BIND_CODE(0x00733400, nfs::anim::BeginWorldAnimationPause);
NFS_DIAGNOSTIC_CODE(0x00733400, nfs::anim::BeginWorldAnimationPause);
NFS_BIND_CODE(0x00733410, nfs::anim::EndWorldAnimationPause);
NFS_DIAGNOSTIC_CODE(0x00733410, nfs::anim::EndWorldAnimationPause);
