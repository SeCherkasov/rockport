#include "game/lua/bindings/gameplay_message_tables.h"
#include "core/hook.h"

// All builders borrow their original two cdecl cells. The state is held
// immediately; the message is deliberately captured later by each C++ stage.
#define MESSAGE_TABLE_FRONT_AS(Result, Name) \
Result GameplayMessageTables::Name(ValueStack*, void*) { \
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t" \
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t" \
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t" \
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret" \
        : : [body] "i"(&GameplayMessageTables::Name##Incoming) : "memory"); \
}

#define MESSAGE_TABLE_FRONT(Name) MESSAGE_TABLE_FRONT_AS(void, Name)

namespace nfs::lua {
MESSAGE_TABLE_FRONT(EngineRev)
MESSAGE_TABLE_FRONT(AudioReflection)
MESSAGE_TABLE_FRONT(BreakerStopCops)
MESSAGE_TABLE_FRONT(TrafficSpeed)
MESSAGE_TABLE_FRONT(GameplayMoment)
MESSAGE_TABLE_FRONT(ControlPathfinder)
MESSAGE_TABLE_FRONT(Finished)
MESSAGE_TABLE_FRONT(RaceTime)
MESSAGE_TABLE_FRONT(SpeechStatus)
MESSAGE_TABLE_FRONT(SpawnCop)
MESSAGE_TABLE_FRONT(MilestoneProgress)
MESSAGE_TABLE_FRONT(MilestoneReached)
MESSAGE_TABLE_FRONT(SimTick)
MESSAGE_TABLE_FRONT_AS(unsigned, EnterSafeHouse)
MESSAGE_TABLE_FRONT_AS(unsigned, NISComplete)
MESSAGE_TABLE_FRONT_AS(unsigned, ChallengePassed)
MESSAGE_TABLE_FRONT_AS(unsigned, Timer)
} // namespace nfs::lua
#undef MESSAGE_TABLE_FRONT
#undef MESSAGE_TABLE_FRONT_AS

NFS_BIND_CODE(0x00620470, nfs::lua::GameplayMessageTables::EngineRev);
NFS_DIAGNOSTIC_CODE(0x00620470, nfs::lua::GameplayMessageTables::EngineRev);
NFS_BIND_CODE(0x00620610, nfs::lua::GameplayMessageTables::AudioReflection);
NFS_DIAGNOSTIC_CODE(0x00620610, nfs::lua::GameplayMessageTables::AudioReflection);
NFS_BIND_CODE(0x00620d30, nfs::lua::GameplayMessageTables::BreakerStopCops);
NFS_DIAGNOSTIC_CODE(0x00620d30, nfs::lua::GameplayMessageTables::BreakerStopCops);
NFS_BIND_CODE(0x00622460, nfs::lua::GameplayMessageTables::TrafficSpeed);
NFS_DIAGNOSTIC_CODE(0x00622460, nfs::lua::GameplayMessageTables::TrafficSpeed);
NFS_BIND_CODE(0x00622720, nfs::lua::GameplayMessageTables::GameplayMoment);
NFS_DIAGNOSTIC_CODE(0x00622720, nfs::lua::GameplayMessageTables::GameplayMoment);
NFS_BIND_CODE(0x00625b90, nfs::lua::GameplayMessageTables::ControlPathfinder);
NFS_DIAGNOSTIC_CODE(0x00625b90, nfs::lua::GameplayMessageTables::ControlPathfinder);
NFS_BIND_CODE(0x00625fc0, nfs::lua::GameplayMessageTables::Finished);
NFS_DIAGNOSTIC_CODE(0x00625fc0, nfs::lua::GameplayMessageTables::Finished);
NFS_BIND_CODE(0x006261b0, nfs::lua::GameplayMessageTables::RaceTime);
NFS_DIAGNOSTIC_CODE(0x006261b0, nfs::lua::GameplayMessageTables::RaceTime);
NFS_BIND_CODE(0x006263d0, nfs::lua::GameplayMessageTables::SpeechStatus);
NFS_DIAGNOSTIC_CODE(0x006263d0, nfs::lua::GameplayMessageTables::SpeechStatus);
NFS_BIND_CODE(0x006267a0, nfs::lua::GameplayMessageTables::SpawnCop);
NFS_DIAGNOSTIC_CODE(0x006267a0, nfs::lua::GameplayMessageTables::SpawnCop);

NFS_BIND_CODE(0x00626040, nfs::lua::GameplayMessageTables::MilestoneProgress);
NFS_DIAGNOSTIC_CODE(0x00626040, nfs::lua::GameplayMessageTables::MilestoneProgress);

NFS_BIND_CODE(0x00626090, nfs::lua::GameplayMessageTables::MilestoneReached);
NFS_DIAGNOSTIC_CODE(0x00626090, nfs::lua::GameplayMessageTables::MilestoneReached);

NFS_BIND_CODE(0x00626300, nfs::lua::GameplayMessageTables::SimTick);
NFS_DIAGNOSTIC_CODE(0x00626300, nfs::lua::GameplayMessageTables::SimTick);

NFS_BIND_CODE(0x00625d20, nfs::lua::GameplayMessageTables::EnterSafeHouse);
NFS_DIAGNOSTIC_CODE(0x00625d20, nfs::lua::GameplayMessageTables::EnterSafeHouse);

NFS_BIND_CODE(0x00625e20, nfs::lua::GameplayMessageTables::NISComplete);
NFS_DIAGNOSTIC_CODE(0x00625e20, nfs::lua::GameplayMessageTables::NISComplete);

NFS_BIND_CODE(0x00625f80, nfs::lua::GameplayMessageTables::ChallengePassed);
NFS_DIAGNOSTIC_CODE(0x00625f80, nfs::lua::GameplayMessageTables::ChallengePassed);

NFS_BIND_CODE(0x00626440, nfs::lua::GameplayMessageTables::Timer);
NFS_DIAGNOSTIC_CODE(0x00626440, nfs::lua::GameplayMessageTables::Timer);
