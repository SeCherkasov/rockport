#include "game/anim/directory/directory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct DirectoryEntries {
    static void* Scenario(WorldAnimInstanceDirectory* owner, const volatile int* word) { return owner->GetScenarioArgument(*word); }
    static void* Instance(WorldAnimInstanceDirectory* owner, const void* const volatile* word) { return owner->FindInstanceArgument(*word); }
    static void* Tree(WorldAnimInstanceDirectory* owner, const void* const volatile* word) { return owner->FindTreeArgument(*word); }
    static void* Loaded(WorldAnimInstanceDirectory* owner, const void* const volatile* word) { return owner->FindLoadedArgument(*word); }
    static void AppendLoaded(WorldAnimInstanceDirectory* owner, const volatile unsigned* word) { owner->AppendLoadedArgument(*word); }
    static void AppendTree(WorldAnimInstanceDirectory* owner, void* const volatile* word) { owner->AppendTreeArgument(*word); }
};
#define DIRECTORY_ENTRY(result, name, argument, helper) \
    __attribute__((naked)) result NFS_THISCALL Directory_##name(void*, argument) { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\tadd $8,%%esp\n\tret $4" :: "i"(&DirectoryEntries::helper)); \
    }
DIRECTORY_ENTRY(void*, GetScenario, int, Scenario)
DIRECTORY_ENTRY(void*, FindInstanceByOwner, const void*, Instance)
DIRECTORY_ENTRY(void*, FindTreeDefinition, const void*, Tree)
DIRECTORY_ENTRY(void*, FindLoadedPayload, const void*, Loaded)
DIRECTORY_ENTRY(void, AppendLoadedPayload, unsigned, AppendLoaded)
DIRECTORY_ENTRY(void, AppendTreeDefinition, void*, AppendTree)
#undef DIRECTORY_ENTRY
int NFS_THISCALL Directory_CountInstances(WorldAnimInstanceDirectory* owner) { return owner->CountInstances(); }
void NFS_THISCALL Directory_RemoveTreeDefinitions(WorldAnimInstanceDirectory* owner) { owner->RemoveTreeDefinitions(); }
}  // namespace nfs::anim
NFS_BIND_CODE(0x0044d5c0, nfs::anim::Directory_GetScenario);
NFS_DIAGNOSTIC_CODE(0x0044d5c0, nfs::anim::Directory_GetScenario);
NFS_BIND_CODE(0x0044bfa0, nfs::anim::Directory_CountInstances);
NFS_DIAGNOSTIC_CODE(0x0044bfa0, nfs::anim::Directory_CountInstances);
NFS_BIND_CODE(0x0044bfe0, nfs::anim::Directory_FindInstanceByOwner);
NFS_DIAGNOSTIC_CODE(0x0044bfe0, nfs::anim::Directory_FindInstanceByOwner);
NFS_BIND_CODE(0x0044eb20, nfs::anim::Directory_FindTreeDefinition);
NFS_DIAGNOSTIC_CODE(0x0044eb20, nfs::anim::Directory_FindTreeDefinition);
NFS_BIND_CODE(0x0044ecd0, nfs::anim::Directory_FindLoadedPayload);
NFS_DIAGNOSTIC_CODE(0x0044ecd0, nfs::anim::Directory_FindLoadedPayload);
NFS_BIND_CODE(0x0044ed20, nfs::anim::Directory_AppendLoadedPayload);
NFS_DIAGNOSTIC_CODE(0x0044ed20, nfs::anim::Directory_AppendLoadedPayload);
NFS_BIND_CODE(0x0044ec70, nfs::anim::Directory_AppendTreeDefinition);
NFS_DIAGNOSTIC_CODE(0x0044ec70, nfs::anim::Directory_AppendTreeDefinition);
NFS_BIND_CODE(0x0044bee0, nfs::anim::Directory_RemoveTreeDefinitions);
NFS_DIAGNOSTIC_CODE(0x0044bee0, nfs::anim::Directory_RemoveTreeDefinitions);
