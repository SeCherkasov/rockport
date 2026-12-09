#include "game/audio/banks/message_bank_directory_lookup.h"
#include "core/hook.h"
#include <cstddef>

namespace nfs::audio {
namespace {
struct __attribute__((may_alias)) CachedEntryHandle {
    void* volatile entry;
    volatile int identity;
};
struct __attribute__((may_alias)) EntryIdentityPrefix {
    unsigned char unk_00[8];
    volatile int identity;
};
static_assert(sizeof(CachedEntryHandle) == 8);
static_assert(offsetof(CachedEntryHandle, entry) == 0);
static_assert(offsetof(CachedEntryHandle, identity) == 4);
static_assert(offsetof(EntryIdentityPrefix, identity) == 8);
} // namespace

int MessageBankDirectoryLookup::CheckEntryHandle(void* handle, unsigned) {
    auto* const cached = static_cast<CachedEntryHandle*>(handle);
    const int identity = cached->identity;
    if (identity < 0) return identity;
    void* const entry = cached->entry;
    if (entry == nullptr) return -6;
    if (identity == static_cast<EntryIdentityPrefix*>(entry)->identity) return 0;
    // Clearing the pointer precedes publishing the invalid identity, even when
    // the two words alias storage observed by a subsequent caller.
    cached->entry = nullptr;
    cached->identity = -3;
    return -3;
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00831304, nfs::audio::MessageBankDirectoryLookup::CheckEntryHandle);
NFS_DIAGNOSTIC_CODE(0x00831304, nfs::audio::MessageBankDirectoryLookup::CheckEntryHandle);
NFS_BIND_CODE(0x008313f3, nfs::audio::MessageBankDirectoryLookup::CheckEntryHandle);
NFS_DIAGNOSTIC_CODE(0x008313f3, nfs::audio::MessageBankDirectoryLookup::CheckEntryHandle);
