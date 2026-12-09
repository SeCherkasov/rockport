#include "game/nis/nisactivity.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::nis {
namespace {
NISActivity& Whole(void* face, unsigned offset) {
    return *reinterpret_cast<NISActivity*>(reinterpret_cast<unsigned>(face) - offset);
}
}  // namespace
struct NISActivityPlaybackEntries {
    static void Playing(NISActivity* object, volatile unsigned* dt) { object->UpdatePlayingArgument(*dt); }
    static void Input(NISActivity* object, volatile unsigned* player) { object->HandleInputArgument(*player); }
    static bool Task(void* face, void* task, const volatile unsigned* dt) { return Whole(face, 8).OnTaskArguments(task, *dt); }
    static void Remove(NISActivity* object, void* const volatile* car) { object->RemoveCarArgument(*car); }
    static void Keep(void* face, volatile unsigned* key, volatile unsigned* car) { Whole(face, 0x48).KeepCarArguments(*key, *car); }
    static void Preload(NISActivity* object) { object->UpdatePreloading(); }
    static void Resume(void* face) { Whole(face, 0x48).ResumeCars(); }
};
void NFS_THISCALL NISActivity_OnMovieComplete(void* object, unsigned) {
    static_cast<NISActivity*>(object)->OnMovieComplete();
}
__attribute__((naked)) bool NFS_THISCALL NISActivity_OnTask(void*, unsigned, float) {
    asm volatile("lea 8(%%esp),%%eax\n\tpush %%eax\n\t"
                 "push 8(%%esp)\n\tpush %%ecx\n\tcall %P0\n\tadd $12,%%esp\n\tret $8"
                 :: "i"(&NISActivityPlaybackEntries::Task));
}
__attribute__((naked)) void NFS_THISCALL RemoveCar_6fb930(void*, void*) {
    asm volatile("push %%ecx\n\tlea 8(%%esp),%%eax\n\tpush %%eax\n\t"
                 "push %%ecx\n\tcall %P0\n\tadd $8,%%esp\n\tpop %%ecx\n\tret $4"
                 :: "i"(&NISActivityPlaybackEntries::Remove));
}
__attribute__((naked)) void NFS_THISCALL Keep_6fc920(void*, unsigned, void*) {
    asm volatile("lea 8(%%esp),%%eax\n\tpush %%eax\n\t"
                 "lea 8(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $12,%%esp\n\tret $8"
                 :: "i"(&NISActivityPlaybackEntries::Keep));
}
__attribute__((naked)) void NFS_THISCALL Sweep_6f7440(void*, unsigned) {
    asm volatile("push %%ecx\n\tpush %%ecx\n\tcall %P0\n\t"
                 "add $4,%%esp\n\tpop %%ecx\n\tret $4"
                 :: "i"(&NISActivityPlaybackEntries::Resume));
}
void NFS_THISCALL Step_6f74f0(void* face) { Whole(face, 0x48).UpdateLoadingState(); }
void NFS_THISCALL Latch_6fd1d0(void* face) { Whole(face, 0x48).LatchReady(); }
void NFS_THISCALL FinishNis(void* face) {
    Whole(face, 0x2c).Finish();
}

void NFS_THISCALL FinishNisFromInterface(void* face) {
    FinishNis(static_cast<char*>(face) - 0x1c);
}
}  // namespace nfs::nis

namespace nfs::ai {
__attribute__((naked)) void NFS_THISCALL Update_6ea750(void*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&nis::NISActivityPlaybackEntries::Playing));
}
unsigned char NFS_THISCALL SkipOverNis_6ea960(void* face) {
    return reinterpret_cast<nis::NISActivity*>(reinterpret_cast<unsigned>(face) - 0x48u)->Skip();
}
__attribute__((naked)) void NFS_THISCALL JoyHandle_6ef570(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&nis::NISActivityPlaybackEntries::Input));
}
void NFS_THISCALL Begin_6f5750(void* object) { static_cast<nis::NISActivity*>(object)->Begin(); }
void NFS_THISCALL Start_6f7230(void* object) { static_cast<nis::NISActivity*>(object)->UpdateLoading(); }
}  // namespace nfs::ai
namespace nfs::file {
__attribute__((naked)) void NFS_THISCALL NISActivity_UpdatePreloading(void*) {
    asm volatile("push %%ecx\n\tpush %%ecx\n\tcall %P0\n\t"
                 "add $4,%%esp\n\tpop %%ecx\n\tret"
                 :: "i"(&nis::NISActivityPlaybackEntries::Preload));
}
}  // namespace nfs::file

NFS_BIND_CODE(0x006ea750, nfs::ai::Update_6ea750);
NFS_DIAGNOSTIC_CODE(0x006ea750, nfs::ai::Update_6ea750);
NFS_BIND_CODE(0x006ea960, nfs::ai::SkipOverNis_6ea960);
NFS_DIAGNOSTIC_CODE(0x006ea960, nfs::ai::SkipOverNis_6ea960);
NFS_BIND_CODE(0x006ef530, nfs::nis::NISActivity_OnMovieComplete);
NFS_DIAGNOSTIC_CODE(0x006ef530, nfs::nis::NISActivity_OnMovieComplete);
NFS_BIND_CODE(0x006ef570, nfs::ai::JoyHandle_6ef570);
NFS_DIAGNOSTIC_CODE(0x006ef570, nfs::ai::JoyHandle_6ef570);
NFS_BIND_CODE(0x006f58d0, nfs::nis::NISActivity_OnTask);
NFS_DIAGNOSTIC_CODE(0x006f58d0, nfs::nis::NISActivity_OnTask);
NFS_BIND_CODE(0x006fb930, nfs::nis::RemoveCar_6fb930);
NFS_DIAGNOSTIC_CODE(0x006fb930, nfs::nis::RemoveCar_6fb930);
NFS_BIND_CODE(0x006f5750, nfs::ai::Begin_6f5750);
NFS_DIAGNOSTIC_CODE(0x006f5750, nfs::ai::Begin_6f5750);
NFS_BIND_CODE(0x006f7230, nfs::ai::Start_6f7230);
NFS_DIAGNOSTIC_CODE(0x006f7230, nfs::ai::Start_6f7230);
NFS_BIND_CODE(0x006f7520, nfs::nis::FinishNis);
NFS_DIAGNOSTIC_CODE(0x006f7520, nfs::nis::FinishNis);
NFS_BIND_CODE(0x006ef490, nfs::file::NISActivity_UpdatePreloading);
NFS_DIAGNOSTIC_CODE(0x006ef490, nfs::file::NISActivity_UpdatePreloading);
NFS_BIND_CODE(0x006f7440, nfs::nis::Sweep_6f7440);
NFS_DIAGNOSTIC_CODE(0x006f7440, nfs::nis::Sweep_6f7440);
NFS_BIND_CODE(0x006f74f0, nfs::nis::Step_6f74f0);
NFS_DIAGNOSTIC_CODE(0x006f74f0, nfs::nis::Step_6f74f0);
NFS_BIND_CODE(0x006fc920, nfs::nis::Keep_6fc920);
NFS_DIAGNOSTIC_CODE(0x006fc920, nfs::nis::Keep_6fc920);
NFS_BIND_CODE(0x006fd1d0, nfs::nis::Latch_6fd1d0);
NFS_DIAGNOSTIC_CODE(0x006fd1d0, nfs::nis::Latch_6fd1d0);

NFS_BIND_CODE(0x006fd270, nfs::nis::FinishNisFromInterface);
NFS_DIAGNOSTIC_CODE(0x006fd270, nfs::nis::FinishNisFromInterface);
