#include "game/sim/quick_game.h"
#include "core/hook.h"
namespace nfs::sim {
void NFS_THISCALL QuickGame_CreateCars(void* self, const float* where) {
    static_cast<QuickGame*>(self)->CreateCars(where);
}
bool QuickGame_ShouldPauseInput() { return QuickGame::ShouldPauseInput(); }
struct QuickGameEntries {
    static float ManageTime(QuickGame* self, const float& step, float& current) {
        return self->ManageTimeArguments(step, current);
    }
};
bool NFS_THISCALL QuickGame_OnTask(void* self, void* task, unsigned) {
    return QuickGame::FromInterface(self, 8u).OwnsTask(task);
}
int NFS_THISCALL Step_6f5140(void* self, int state) {
    return reinterpret_cast<QuickGame*>(reinterpret_cast<unsigned>(self) - 0x50u)->AdvanceState(state);
}
void QuickGame_HandleSkipFEOptions() { QuickGame::ConfigureStartupRace(); }
void QuickGame_CreatePlayers() { QuickGame::CreatePlayers(); }
void NFS_THISCALL QuickGame_RaceReset(void* self) { QuickGame::FromInterface(self, 0x60u).ResetRace(); }
void NFS_THISCALL QuickGame_OnBeginState(void* self) { static_cast<QuickGame*>(self)->BeginState(); }
__attribute__((naked)) float NFS_THISCALL QuickGame_OnManageTime(void*, float, float) {
    asm volatile("lea 8(%%esp),%%eax\n\tpush %%eax\n\tlea 8(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
        "subl $0x48,(%%esp)\n\tcall %P0\n\tlea 12(%%esp),%%esp\n\tret $8" :: "i"(&QuickGameEntries::ManageTime));
}
}
namespace nfs::ai {
bool NFS_THISCALL Ready_6eef20(void* self) { return static_cast<sim::QuickGame*>(self)->IsStateDone(); }
}
NFS_BIND_CODE(0x006e9ff0, nfs::sim::QuickGame_OnTask);
NFS_DIAGNOSTIC_CODE(0x006e9ff0, nfs::sim::QuickGame_OnTask);
NFS_BIND_CODE(0x006ea040, nfs::sim::QuickGame_HandleSkipFEOptions);
NFS_DIAGNOSTIC_CODE(0x006ea040, nfs::sim::QuickGame_HandleSkipFEOptions);
NFS_BIND_CODE(0x006eef20, nfs::ai::Ready_6eef20);
NFS_DIAGNOSTIC_CODE(0x006eef20, nfs::ai::Ready_6eef20);
NFS_BIND_CODE(0x006f2700, nfs::sim::QuickGame_CreatePlayers);
NFS_DIAGNOSTIC_CODE(0x006f2700, nfs::sim::QuickGame_CreatePlayers);
NFS_BIND_CODE(0x006f4760, nfs::sim::QuickGame_RaceReset);
NFS_DIAGNOSTIC_CODE(0x006f4760, nfs::sim::QuickGame_RaceReset);
NFS_BIND_CODE(0x006f4ea0, nfs::sim::QuickGame_OnBeginState);
NFS_DIAGNOSTIC_CODE(0x006f4ea0, nfs::sim::QuickGame_OnBeginState);
NFS_BIND_CODE(0x006f4d10, nfs::sim::QuickGame_OnManageTime);
NFS_DIAGNOSTIC_CODE(0x006f4d10, nfs::sim::QuickGame_OnManageTime);
NFS_BIND_CODE(0x006f5140, nfs::sim::Step_6f5140);
NFS_DIAGNOSTIC_CODE(0x006f5140, nfs::sim::Step_6f5140);
NFS_BIND_CODE(0x006f47a0, nfs::sim::QuickGame_CreateCars);
NFS_DIAGNOSTIC_CODE(0x006f47a0, nfs::sim::QuickGame_CreateCars);
NFS_BIND_CODE(0x006eed40, nfs::sim::QuickGame_ShouldPauseInput);
NFS_DIAGNOSTIC_CODE(0x006eed40, nfs::sim::QuickGame_ShouldPauseInput);
