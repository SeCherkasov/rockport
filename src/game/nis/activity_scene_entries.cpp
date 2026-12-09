#include "game/nis/nisactivity.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::nis {
namespace {
const NISActivity& CinematicOwner(const sim::CinematicInterface* face) {
    return *reinterpret_cast<const NISActivity*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(NISActivity, firstInterface));
}

NISActivity& Whole(void* face) {
    return *reinterpret_cast<NISActivity*>(reinterpret_cast<unsigned>(face) - 0x48u);
}
}  // namespace
struct NISActivitySceneEntries {
    static void SetStart(void* face, const float* position,
                         const volatile unsigned* angle) {
        Whole(face).SetStartLocationArgument(position, *angle);
    }
    static void SetRenderStart(void* face, const float* position,
                               const volatile unsigned* angle, volatile unsigned* positionWord) {
        Whole(face).SetRenderStartLocationArgument(position, *angle, *positionWord);
    }
    static bool GetNISStart(NISActivity* activity, float* const volatile* out) {
        return activity->GetNISStartLocationArgument(*out);
    }
};
__attribute__((naked)) void NFS_THISCALL NISActivity_SetStartLocation(
    void*, const float*, float) {
    asm volatile("lea 8(%%esp),%%eax\n\tpush %%eax\n\t"
                 "push 8(%%esp)\n\tpush %%ecx\n\tcall %P0\n\t"
                 "add $12,%%esp\n\tret $8"
                 :: "i"(&NISActivitySceneEntries::SetStart));
}
void NFS_THISCALL NISActivity_SetSceneName(void* face, const char* name) {
    Whole(face).SetSceneName(name);
}
void NFS_THISCALL NISActivity_SetSecondarySceneName(void* face, const char* name) {
    Whole(face).SetSecondarySceneName(name);
}
void* NFS_THISCALL NISActivity_GetSceneOrFallback(void* face) {
    return Whole(face).GetSceneOrFallback();
}
__attribute__((naked)) void NFS_THISCALL NISActivity_SetRenderStartLocation(
    void*, const float*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 "lea 12(%%esp),%%eax\n\tpush %%eax\n\t"
                 "push 12(%%esp)\n\tpush %%ecx\n\tcall %P0\n\t"
                 "add $16,%%esp\n\tret $8"
                 :: "i"(&NISActivitySceneEntries::SetRenderStart));
}
float* NFS_THISCALL NISActivity_GetStartLocation(void* face) {
    return Whole(face).GetStartLocation();
}
__attribute__((naked)) bool NFS_THISCALL NISActivity_GetNISStartLocation(
    void*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&NISActivitySceneEntries::GetNISStart));
}
void NFS_THISCALL NISActivity_UnloadIfPlaying(void* activity) {
    static_cast<NISActivity*>(activity)->UnloadIfPlaying();
}
void NFS_THISCALL NISActivity_Unload(void* activity) {
    static_cast<NISActivity*>(activity)->Unload();
}
float* NFS_THISCALL NISActivity_GetRaceStartLocation(void* face) {
    return Whole(face).GetRaceStartLocation();
}

int NFS_THISCALL NISActivityKindEntry(const sim::CinematicInterface* face) {
    static_assert(offsetof(NISActivity, kind) - offsetof(NISActivity, firstInterface) == 0x2b4);
    return CinematicOwner(face).kind;
}

unsigned NFS_THISCALL HasPlayingSceneState(const sim::CinematicInterface* face) {
    static_assert(offsetof(NISActivity, sceneState) - offsetof(NISActivity, firstInterface) == 0x2ac);
    return CinematicOwner(face).sceneState == 5u;
}

unsigned NFS_THISCALL HasSceneKindFour(const sim::CinematicInterface* face) {
    return CinematicOwner(face).kind == 4;
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x006ea330, nfs::nis::NISActivity_SetStartLocation);
NFS_DIAGNOSTIC_CODE(0x006ea330, nfs::nis::NISActivity_SetStartLocation);
NFS_BIND_CODE(0x006ea410, nfs::nis::NISActivity_SetSceneName);
NFS_DIAGNOSTIC_CODE(0x006ea410, nfs::nis::NISActivity_SetSceneName);
NFS_BIND_CODE(0x006ea450, nfs::nis::NISActivity_SetSecondarySceneName);
NFS_DIAGNOSTIC_CODE(0x006ea450, nfs::nis::NISActivity_SetSecondarySceneName);
NFS_BIND_CODE(0x006ea2e0, nfs::nis::NISActivity_GetSceneOrFallback);
NFS_DIAGNOSTIC_CODE(0x006ea2e0, nfs::nis::NISActivity_GetSceneOrFallback);
NFS_BIND_CODE(0x006ea390, nfs::nis::NISActivity_SetRenderStartLocation);
NFS_DIAGNOSTIC_CODE(0x006ea390, nfs::nis::NISActivity_SetRenderStartLocation);
NFS_BIND_CODE(0x006ea400, nfs::nis::NISActivity_GetStartLocation);
NFS_DIAGNOSTIC_CODE(0x006ea400, nfs::nis::NISActivity_GetStartLocation);
NFS_BIND_CODE(0x006ea490, nfs::nis::NISActivity_GetNISStartLocation);
NFS_DIAGNOSTIC_CODE(0x006ea490, nfs::nis::NISActivity_GetNISStartLocation);
NFS_BIND_CODE(0x006ef420, nfs::nis::NISActivity_GetRaceStartLocation);
NFS_DIAGNOSTIC_CODE(0x006ef420, nfs::nis::NISActivity_GetRaceStartLocation);

NFS_BIND_CODE(0x006ea5a0, nfs::nis::NISActivity_Unload);
NFS_DIAGNOSTIC_CODE(0x006ea5a0, nfs::nis::NISActivity_Unload);
NFS_BIND_CODE(0x006ea600, nfs::nis::NISActivity_UnloadIfPlaying);
NFS_DIAGNOSTIC_CODE(0x006ea600, nfs::nis::NISActivity_UnloadIfPlaying);

NFS_BIND_CODE(0x006fd180, nfs::nis::NISActivityKindEntry);
NFS_DIAGNOSTIC_CODE(0x006fd180, nfs::nis::NISActivityKindEntry);

NFS_BIND_CODE(0x006fd1a0, nfs::nis::HasPlayingSceneState);
NFS_DIAGNOSTIC_CODE(0x006fd1a0, nfs::nis::HasPlayingSceneState);
NFS_BIND_CODE(0x006fd200, nfs::nis::HasSceneKindFour);
NFS_DIAGNOSTIC_CODE(0x006fd200, nfs::nis::HasSceneKindFour);
