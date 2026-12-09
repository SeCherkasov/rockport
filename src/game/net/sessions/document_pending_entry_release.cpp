#include "game/net/containers/filtered_list.h"
#include "game/net/sessions/document_pending_entries.h"
#include "core/hook.h"
#include <bit>

namespace nfs::net {
int Field18_83e390(const void*);

// Borrowed release-policy prefix, not a vtable or allocation/extent claim.
struct __attribute__((may_alias)) PendingEntryReleaser {
    unsigned char unk_00[4];
    void (*release)(void*);
    unsigned char unk_08[0x44];
    unsigned pendingCount;
};
static_assert(offsetof(PendingEntryReleaser, release) == 4);
static_assert(offsetof(PendingEntryReleaser, pendingCount) == 0x4c);
namespace {
struct __attribute__((may_alias)) PendingPayload {
    unsigned char unk_00[0x10];
    unsigned char flags;
    unsigned char unk_11[3];
    void* payload;
};
static_assert(offsetof(PendingPayload, flags) == 0x10);
static_assert(offsetof(PendingPayload, payload) == 0x14);

void ReleaseRemoved(PendingEntryReleaser* owner, PendingPayload* removed) {
    if (removed == nullptr)
        return;
    auto* const policy = static_cast<volatile PendingEntryReleaser*>(owner);
    void* const payload = static_cast<volatile PendingPayload*>(removed)->payload;
    policy->release(payload);
    // The first callback may replace the hook, so the second call reads it anew.
    policy->release(removed);
}
PendingPayload* Remove(void* list, int index) {
    return reinterpret_cast<PendingPayload*>(::nfs::net::FilteredList::RemoveAt(::nfs::net::FilteredList::Borrow(list), index));
}
}

void DocumentPendingEntries::RemoveAt(DocumentPendingEntries* document, int index) {
    auto* const view = static_cast<volatile DocumentPendingEntries*>(document);
    if (::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(view->entries), index) != nullptr) {
        auto* const owner = static_cast<volatile PendingEntryReleaser*>(view->releaseOwner);
        if (owner != nullptr)
            owner->pendingCount = owner->pendingCount - 1u;
    }
    void* const list = view->entries;
    PendingEntryReleaser* const owner = view->releaseOwner;
    if (index >= 0)
        ReleaseRemoved(owner, Remove(list, index));
}

extern "C" void __attribute__((noipa, force_align_arg_pointer))
DocumentPendingEntriesPurge(DocumentPendingEntries* document,
                            const volatile int* flagged) {
    if (document == nullptr)
        return;
    auto* const view = static_cast<volatile DocumentPendingEntries*>(document);
    void* const initialList = view->entries;
    if (initialList == nullptr)
        return;
    // Native DEC wraps the full count before testing its sign.
    int index = std::bit_cast<int>(static_cast<unsigned>(Field18_83e390(initialList)) - 1u);
    while (index >= 0) {
        auto* const entry = static_cast<volatile PendingPayload*>(
            ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(view->entries), index));
        if (entry != nullptr && (*flagged == 0 || (entry->flags & 1u) != 0)) {
            void* const list = view->entries;
            PendingEntryReleaser* const owner = view->releaseOwner;
            ReleaseRemoved(owner, Remove(list, index));
            // Unlike RemoveAt, this decrements after both callbacks, on the fresh owner.
            // The selected entry counts even when removal returned null.
            auto* const freshOwner = static_cast<volatile PendingEntryReleaser*>(view->releaseOwner);
            freshOwner->pendingCount = freshOwner->pendingCount - 1u;
        }
        --index;
    }
}
}

NFS_BIND_CODE(0x00837590, nfs::net::DocumentPendingEntries::RemoveAt);
NFS_DIAGNOSTIC_CODE(0x00837590, nfs::net::DocumentPendingEntries::RemoveAt);
