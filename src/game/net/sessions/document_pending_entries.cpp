#include "game/net/containers/filtered_list.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/net/sessions/document_pending_entries.h"
#include "core/hook.h"

namespace nfs::net {
// Borrowed header prefix: only the observed state/class/flags are named.
// No bound for the header's name or complete allocation is asserted.
struct __attribute__((may_alias)) DocumentHeaderState {
    unsigned char unk_00[0xf0];
    unsigned state;
    unsigned char unk_F4[3];
    signed char kind;
    unsigned flags;

    int HasFlag(unsigned mask) const { return (flags & mask) != 0 ? 1 : 0; }
    int IsClass(unsigned char value) const {
        return static_cast<unsigned char>(kind) == value ? 1 : 0;
    }
    int IsShownInStateOne() const {
        if (state != 1) {
            return 0;
        }
        return HasFlag(0x2000u);
    }
    unsigned TakeNotificationFlags() {
        const unsigned masked = flags & 0x04428c08u;
        if ((masked & 0x04000000u) != 0) {
            flags &= 0xfbbd73f7u;
        }
        return masked;
    }
};
static_assert(offsetof(DocumentHeaderState, state) == 0xf0);
static_assert(offsetof(DocumentHeaderState, kind) == 0xf7);
static_assert(offsetof(DocumentHeaderState, flags) == 0xf8);

int Field18_83e390(const void* list);

namespace {
// Only the offsets this ordering policy observes are described. None of
// these borrowed prefixes asserts the allocation size or the name's bound.
struct __attribute__((may_alias)) PendingEntryOrderView {
    unsigned char unk_00[0x100];
    DocumentPendingEntries* document;
};
struct __attribute__((may_alias)) DocumentOrderHeaderLink {
    void* header;
};
struct __attribute__((may_alias)) DocumentOrderClassView {
    unsigned char unk_00[0xf7];
    signed char kind;
};
static_assert(offsetof(PendingEntryOrderView, document) == 0x100);
static_assert(offsetof(DocumentOrderHeaderLink, header) == 0);
static_assert(offsetof(DocumentOrderClassView, kind) == 0xf7);

struct DocumentEntryOrder {
    void* left;
    void* right;
    DocumentPendingEntries* leftRecord;
    DocumentPendingEntries* rightRecord;
    int leftClass;
    int rightClass;

    void CaptureRecords() {
        leftRecord = static_cast<PendingEntryOrderView*>(left)->document;
        rightRecord = static_cast<PendingEntryOrderView*>(right)->document;
    }

    void ReadClasses() {
        leftClass = leftRecord != nullptr
            ? static_cast<DocumentOrderClassView*>(
                  reinterpret_cast<DocumentOrderHeaderLink*>(leftRecord)->header)->kind
            : 0;
        rightClass = rightRecord != nullptr
            ? static_cast<DocumentOrderClassView*>(
                  reinterpret_cast<DocumentOrderHeaderLink*>(rightRecord)->header)->kind
            : 0;
    }

    int Compare() const {
        if (leftClass == rightClass) {
            return ::nfs::net::ProtocolAscii::CompareNoCase(
                static_cast<const char*>(left), static_cast<const char*>(right));
        }
        if (leftClass == 1 || rightClass == 1) {
            return leftClass != 1 ? 1 : -1;
        }
        return leftClass <= rightClass ? 1 : -1;
    }
};

// These methods read and update a DWORD, unlike the byte used by Select.
// This is only a borrowed flag view, not an entry allocation-size claim.
struct __attribute__((may_alias)) PendingMessageFlags {
    unsigned char unk_00[0x10];
    unsigned flags;

    bool IsUnread() const { return (flags & 1u) == 0; }
    void MarkRead() { flags |= 1u; }
};
static_assert(offsetof(PendingMessageFlags, flags) == 0x10);
static_assert(sizeof(PendingMessageFlags::flags) == 4);

// The length is held once. The list itself stays borrowed and is reloaded
// before every element lookup, including after a preceding lookup callback.
struct PendingEntryTraversal {
    DocumentPendingEntries* document;
    const int count;

    explicit PendingEntryTraversal(DocumentPendingEntries* source)
        : document(source), count(Field18_83e390(source->entries)) {}

    void* Read(int index) const {
        return ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(document->entries), index);
    }
};

// Only the comparison word and eligibility flag of each borrowed entry are known.
struct __attribute__((may_alias)) PendingEntry {
    unsigned char unk_00[0x0c];
    unsigned value;
    unsigned char flags;
};
static_assert(offsetof(PendingEntry, value) == 0x0c);
static_assert(offsetof(PendingEntry, flags) == 0x10);
}

// 0x00837190. The peer name begins at the header's first byte.
const char* DocumentPendingEntries::Name(const DocumentPendingEntries* document) {
    return reinterpret_cast<const char*>(document->header);
}

// 0x008371C0. The original requires both the record and its header.
unsigned DocumentPendingEntries::HasRosterFlag18(const DocumentPendingEntries* document) {
    return (document->header->flags >> 18) & 1u;
}

// 0x00837220. Widen only the request halfword before applying the full input mask.
int DocumentPendingEntries::HasRequestMask(DocumentPendingEntries* document, unsigned mask) {
    if (document == nullptr) { return 0; }
    return (mask & document->requestMask) != 0 ? 1 : 0;
}

// 0x00837240. A missing record has no header bit two.
int DocumentPendingEntries::HasHeaderBitTwo(DocumentPendingEntries* document) {
    if (document == nullptr) { return 0; }
    DocumentHeaderState* const header = document->header;
    return static_cast<int>((header->flags >> 2) & 1u);
}

// 0x00837260. This secondary-word query deliberately has no null guard.
int DocumentPendingEntries::IsSecondaryWordOne(DocumentPendingEntries* document) {
    return document->secondaryWord == 1 ? 1 : 0;
}

// 0x00837270. Sign-extend the class byte; a missing record answers zero.
int DocumentPendingEntries::ReadHeaderClass(DocumentPendingEntries* document) {
    if (document == nullptr) { return 0; }
    DocumentHeaderState* const header = document->header;
    return header->kind;
}

// 0x00837290. Class comparisons deliberately dereference the record and header.
int DocumentPendingEntries::IsHeaderClassFive(DocumentPendingEntries* document) {
    DocumentHeaderState* const header = document->header;
    return header->IsClass(5);
}

// 0x008372B0. Class comparisons deliberately dereference the record and header.
int DocumentPendingEntries::IsHeaderClassOne(DocumentPendingEntries* document) {
    DocumentHeaderState* const header = document->header;
    return header->IsClass(1);
}

// 0x008372D0. A missing record is shown, as in the original query.
int DocumentPendingEntries::IsShown(DocumentPendingEntries* document) {
    if (document == nullptr) { return 1; }
    DocumentHeaderState* const header = document->header;
    return header->HasFlag(0x2000u);
}

// 0x008373A0. Return the complete header state word without a null policy.
unsigned DocumentPendingEntries::ReadHeaderState(DocumentPendingEntries* document) {
    DocumentHeaderState* const header = document->header;
    return header->state;
}

// 0x008373B0. Hold one header while checking state before its shown flag.
int DocumentPendingEntries::IsShownInStateOne(DocumentPendingEntries* document) {
    DocumentHeaderState* const header = document->header;
    return header->IsShownInStateOne();
}

// 0x00837580. Preserve the complete list-count reply bits as unsigned.
unsigned DocumentPendingEntries::CountEntries(DocumentPendingEntries* document) {
    return static_cast<unsigned>(Field18_83e390(document->entries));
}

// 0x00837B70. Return the masked pre-clear flags, clearing the group only on its top bit.
unsigned DocumentPendingEntries::TakeNotificationFlags(DocumentPendingEntries* document) {
    DocumentHeaderState* const header = document->header;
    return header->TakeNotificationFlags();
}

// 0x00838020. The first two callback words do not participate in ordering.
int DocumentPendingEntries::CompareEntries(void*, void*, void* left, void* right) {
    DocumentEntryOrder order{left, right};
    order.CaptureRecords();
    order.ReadClasses();
    return order.Compare();
}

// 0x008373E0. A missing entry is neither marked nor replaced.
void* DocumentPendingEntries::TakeAt(DocumentPendingEntries* document,
                                     int index, int mark) {
    void* const entry = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(document->entries), index);
    if (entry == nullptr) {
        return nullptr;
    }
    if (mark != 0) {
        static_cast<PendingMessageFlags*>(entry)->MarkRead();
    }
    return entry;
}

// 0x00837410. Keep the original signed start/count walk and first-match order.
void* DocumentPendingEntries::FirstUnread(DocumentPendingEntries* document,
                                          int start, int mark) {
    PendingEntryTraversal walk{document};
    for (int index = start; index < walk.count; ++index) {
        void* const entry = walk.Read(index);
        if (entry == nullptr) {
            continue;
        }
        auto* const flags = static_cast<PendingMessageFlags*>(entry);
        if (!flags->IsUnread()) {
            continue;
        }
        if (mark == 0) {
            return entry;
        }
        flags->MarkRead();
        return entry;
    }
    return nullptr;
}

// 0x00837530. Absent entries do not contribute to the unread count.
int DocumentPendingEntries::CountUnread(DocumentPendingEntries* document) {
    PendingEntryTraversal walk{document};
    int remaining = 0;
    for (int index = 0; index < walk.count; ++index) {
        void* const entry = walk.Read(index);
        if (entry != nullptr &&
            static_cast<PendingMessageFlags*>(entry)->IsUnread()) {
            ++remaining;
        }
    }
    return remaining;
}

// 0x00837660. Reload the list after purge, destroy it, then clear its slot.
void DocumentPendingEntries::Clear(DocumentPendingEntries* document) {
    DocumentPendingEntries::Purge(document, 0);
    FilteredList::Destroy(static_cast<FilteredList*>(document->entries));
    document->entries = nullptr;
}

// 0x00837E90. Prefer flagged entries, retry the whole set only when none wins.
int DocumentPendingEntries::ServeNext(void*, DocumentPendingEntries* document) {
    unsigned smallest = 0xffffffffu;
    int index = DocumentPendingEntries::SelectSmallest(document, 1, &smallest);
    if (index <= -1) {
        index = DocumentPendingEntries::SelectSmallest(document, 0, &smallest);
        if (index <= -1) {
            return -1;
        }
    }
    DocumentPendingEntries::RemoveAt(document, index);
    return 0;
}

// Addresses refer to the two original public argument cells, not snapshots.
extern "C" int __attribute__((noipa, force_align_arg_pointer))
DocumentPendingEntriesSelect(DocumentPendingEntries* document,
                             const volatile int* flagged,
                             unsigned* const volatile* output) {
    if (document == nullptr)
        return -1;
    auto* const view = static_cast<volatile DocumentPendingEntries*>(document);
    void* const initialList = view->entries;
    if (initialList == nullptr)
        return -1;

    const int count = Field18_83e390(initialList);
    unsigned best = 0xffffffffu;
    int found = -1;
    for (int index = 0; index < count; ++index) {
        auto* const entry = static_cast<volatile PendingEntry*>(
            ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(view->entries), index));
        if (entry == nullptr)
            continue;
        if (*flagged != 0 && (entry->flags & 1u) == 0)
            continue;
        const unsigned value = entry->value;
        if (value < best) {
            best = value;
            found = index;
        }
    }

    if (found >= 0) {
        *static_cast<volatile unsigned*>(*output) = best;
    } else {
        // Native reads the old word, then reloads the destination before writing.
        const unsigned unchanged = *static_cast<volatile unsigned*>(*output);
        *static_cast<volatile unsigned*>(*output) = unchanged;
    }
    return found;
}

} // namespace nfs::net

NFS_BIND_CODE(0x008373e0, nfs::net::DocumentPendingEntries::TakeAt);
NFS_DIAGNOSTIC_CODE(0x008373e0, nfs::net::DocumentPendingEntries::TakeAt);
NFS_BIND_CODE(0x00837410, nfs::net::DocumentPendingEntries::FirstUnread);
NFS_DIAGNOSTIC_CODE(0x00837410, nfs::net::DocumentPendingEntries::FirstUnread);
NFS_BIND_CODE(0x00837530, nfs::net::DocumentPendingEntries::CountUnread);
NFS_DIAGNOSTIC_CODE(0x00837530, nfs::net::DocumentPendingEntries::CountUnread);
NFS_BIND_CODE(0x00837660, nfs::net::DocumentPendingEntries::Clear);
NFS_DIAGNOSTIC_CODE(0x00837660, nfs::net::DocumentPendingEntries::Clear);
NFS_BIND_CODE(0x00837e90, nfs::net::DocumentPendingEntries::ServeNext);
NFS_DIAGNOSTIC_CODE(0x00837e90, nfs::net::DocumentPendingEntries::ServeNext);

NFS_BIND_CODE(0x00838020, nfs::net::DocumentPendingEntries::CompareEntries);
NFS_DIAGNOSTIC_CODE(0x00838020, nfs::net::DocumentPendingEntries::CompareEntries);

NFS_BIND_CODE(0x00837190, nfs::net::DocumentPendingEntries::Name);
NFS_DIAGNOSTIC_CODE(0x00837190, nfs::net::DocumentPendingEntries::Name);
NFS_BIND_CODE(0x008371c0, nfs::net::DocumentPendingEntries::HasRosterFlag18);
NFS_DIAGNOSTIC_CODE(0x008371c0, nfs::net::DocumentPendingEntries::HasRosterFlag18);
NFS_BIND_CODE(0x00837220, nfs::net::DocumentPendingEntries::HasRequestMask);
NFS_DIAGNOSTIC_CODE(0x00837220, nfs::net::DocumentPendingEntries::HasRequestMask);
NFS_BIND_CODE(0x00837240, nfs::net::DocumentPendingEntries::HasHeaderBitTwo);
NFS_DIAGNOSTIC_CODE(0x00837240, nfs::net::DocumentPendingEntries::HasHeaderBitTwo);
NFS_BIND_CODE(0x00837260, nfs::net::DocumentPendingEntries::IsSecondaryWordOne);
NFS_DIAGNOSTIC_CODE(0x00837260, nfs::net::DocumentPendingEntries::IsSecondaryWordOne);
NFS_BIND_CODE(0x00837270, nfs::net::DocumentPendingEntries::ReadHeaderClass);
NFS_DIAGNOSTIC_CODE(0x00837270, nfs::net::DocumentPendingEntries::ReadHeaderClass);
NFS_BIND_CODE(0x00837290, nfs::net::DocumentPendingEntries::IsHeaderClassFive);
NFS_DIAGNOSTIC_CODE(0x00837290, nfs::net::DocumentPendingEntries::IsHeaderClassFive);
NFS_BIND_CODE(0x008372b0, nfs::net::DocumentPendingEntries::IsHeaderClassOne);
NFS_DIAGNOSTIC_CODE(0x008372b0, nfs::net::DocumentPendingEntries::IsHeaderClassOne);
NFS_BIND_CODE(0x008372d0, nfs::net::DocumentPendingEntries::IsShown);
NFS_DIAGNOSTIC_CODE(0x008372d0, nfs::net::DocumentPendingEntries::IsShown);
NFS_BIND_CODE(0x008373a0, nfs::net::DocumentPendingEntries::ReadHeaderState);
NFS_DIAGNOSTIC_CODE(0x008373a0, nfs::net::DocumentPendingEntries::ReadHeaderState);
NFS_BIND_CODE(0x008373b0, nfs::net::DocumentPendingEntries::IsShownInStateOne);
NFS_DIAGNOSTIC_CODE(0x008373b0, nfs::net::DocumentPendingEntries::IsShownInStateOne);
NFS_BIND_CODE(0x00837580, nfs::net::DocumentPendingEntries::CountEntries);
NFS_DIAGNOSTIC_CODE(0x00837580, nfs::net::DocumentPendingEntries::CountEntries);
NFS_BIND_CODE(0x00837b70, nfs::net::DocumentPendingEntries::TakeNotificationFlags);
NFS_DIAGNOSTIC_CODE(0x00837b70, nfs::net::DocumentPendingEntries::TakeNotificationFlags);
