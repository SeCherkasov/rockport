#include "game/anim/directory/directory.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct DirectoryValueEntries {
    static void Append(WorldAnimInstanceDirectory* owner, const volatile unsigned& value) {
        owner->AppendInstanceValueArgument(value);
    }
    static void RemoveValue(WorldAnimInstanceDirectory* owner, const void* const volatile& value) {
        owner->RemoveInstanceValueArgument(value);
    }
    static void RemoveLoaded(WorldAnimInstanceDirectory* owner, const void* const volatile& value) {
        owner->RemoveLoadedArgumentValue(value);
    }
    static void RemoveInstance(WorldAnimInstanceDirectory* owner, const void* const volatile& value) {
        owner->RemoveInstanceArgument(value);
    }
};

#define DIRECTORY_VALUE_ENTRY(name, type, helper) \
    __attribute__((naked)) void NFS_THISCALL name(void*, type) { \
        asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4" \
                     :: "i"(&DirectoryValueEntries::helper)); \
    }
DIRECTORY_VALUE_ENTRY(AppendValue_44edb0, unsigned, Append)
DIRECTORY_VALUE_ENTRY(RemoveDirectoryInstanceValue, const void*, RemoveValue)
DIRECTORY_VALUE_ENTRY(RemoveDirectoryLoadedPayload, const void*, RemoveLoaded)
DIRECTORY_VALUE_ENTRY(WorldAnimInstanceDirectory_RemoveInstanceEntryAndInfo, const void*, RemoveInstance)
#undef DIRECTORY_VALUE_ENTRY
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044edb0, nfs::anim::AppendValue_44edb0);
NFS_DIAGNOSTIC_CODE(0x0044edb0, nfs::anim::AppendValue_44edb0);
NFS_BIND_CODE(0x0044edf0, nfs::anim::RemoveDirectoryInstanceValue);
NFS_DIAGNOSTIC_CODE(0x0044edf0, nfs::anim::RemoveDirectoryInstanceValue);
NFS_BIND_CODE(0x0044ed60, nfs::anim::RemoveDirectoryLoadedPayload);
NFS_DIAGNOSTIC_CODE(0x0044ed60, nfs::anim::RemoveDirectoryLoadedPayload);
NFS_BIND_CODE(0x0044ef30, nfs::anim::WorldAnimInstanceDirectory_RemoveInstanceEntryAndInfo);
NFS_DIAGNOSTIC_CODE(0x0044ef30, nfs::anim::WorldAnimInstanceDirectory_RemoveInstanceEntryAndInfo);
