#include "game/audio/banks/message_bank_directory_lookup.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int ReleaseRegistryMutex();
int WaitRegistryMutex();
}  // namespace nfs::audio



// LockedSearch, EA library unit 22.

namespace nfs::audio {
// 0x008319AB, 32 bytes. Searches under the registry mutex: 0x00831029
// (cdecl, no words), 0x0083163C (thiscall, ret 0x4) with the key, then
// 0x0083103A (cdecl, no words). Answers the search result. thiscall,
// ret 0x4.
using Mutex8319abFn = int();

int NFS_THISCALL LockedSearch_8319ab(void* self, void* key) {
    ::nfs::Named<Mutex8319abFn>(&::nfs::audio::WaitRegistryMutex)();
    const int result = MessageBankDirectoryLookup::FindExtendedRecord(self, key);
    ::nfs::Named<Mutex8319abFn>(&::nfs::audio::ReleaseRegistryMutex)();
    return result;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008319ab, nfs::audio::LockedSearch_8319ab);
NFS_DIAGNOSTIC_CODE(0x008319ab, nfs::audio::LockedSearch_8319ab);
