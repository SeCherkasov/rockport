#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::net {
struct PendingEntryReleaser;
struct DocumentHeaderState;

// Borrowed prefix of the document record at [session element + 0x100].
// This is not DocumentParserRuntimePrefix or a claim about allocation/extent.
struct __attribute__((may_alias)) DocumentPendingEntries {
    DocumentHeaderState* header;
    unsigned char unk_04[2];
    unsigned short secondaryWord;
    unsigned char unk_08[2];
    unsigned short requestMask;
    void* entries;
    PendingEntryReleaser* releaseOwner;

    // The first word also points at the peer name. Both queries require a record.
    static const char* Name(const DocumentPendingEntries* document) __attribute__((noipa));
    static unsigned HasRosterFlag18(const DocumentPendingEntries* document)
        __attribute__((noipa));

    // Record/header queries share this borrowed prefix, not a complete allocation.
    static int HasRequestMask(DocumentPendingEntries* document, unsigned mask)
        __attribute__((force_align_arg_pointer));
    static int HasHeaderBitTwo(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));
    static int IsSecondaryWordOne(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));
    static int ReadHeaderClass(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));
    static int IsHeaderClassFive(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));
    static int IsHeaderClassOne(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));
    static int IsShown(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));
    static unsigned ReadHeaderState(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));
    static int IsShownInStateOne(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));
    static unsigned CountEntries(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));
    static unsigned TakeNotificationFlags(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));

    // Four-word list callback; both context words are deliberately unused.
    static int CompareEntries(void*, void*, void* left, void* right)
        __attribute__((force_align_arg_pointer));

    // Read/mark an existing entry without claiming its outer record layout.
    static void* TakeAt(DocumentPendingEntries* document, int index, int mark)
        __attribute__((force_align_arg_pointer));
    static void* FirstUnread(DocumentPendingEntries* document, int start, int mark)
        __attribute__((force_align_arg_pointer));
    static int CountUnread(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));
    static void Clear(DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));
    // The unused first word remains in the canonical two-word packet.
    static int ServeNext(void* ignored, DocumentPendingEntries* document)
        __attribute__((force_align_arg_pointer));

    // Cdecl three-word entry. Only the signed index is the formal reply.
    static int SelectSmallest(DocumentPendingEntries* document, int flagged,
                              unsigned* smallest);
    static void __attribute__((noipa, force_align_arg_pointer))
        RemoveAt(DocumentPendingEntries* document, int index);
    static void Purge(DocumentPendingEntries* document, int flagged);
};
static_assert(offsetof(DocumentPendingEntries, header) == 0);
static_assert(offsetof(DocumentPendingEntries, secondaryWord) == 0x06);
static_assert(sizeof(DocumentPendingEntries::secondaryWord) == 2);
static_assert(offsetof(DocumentPendingEntries, requestMask) == 0x0a);
static_assert(sizeof(DocumentPendingEntries::requestMask) == 2);
static_assert(offsetof(DocumentPendingEntries, entries) == 0x0c);
static_assert(offsetof(DocumentPendingEntries, releaseOwner) == 0x10);

} // namespace nfs::net
