#include "game/file/archives/streaming_metrics.h"
#include "game/render/resources/pending_solid_resources.h"
#include "game/file/archives/sorted_record_table.h"
#include "game/file/archives/solid_section_registry.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/containers/linked_list.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/exit_registry.h"
#include "game/time/clock.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::file {
constinit containers::RingLinks SolidSectionRegistry::loadedSections_{};
constinit SolidSectionRegistry::ObjectPresenceTable SolidSectionRegistry::objectPresence_{};

struct __attribute__((may_alias)) SolidSectionDetachArguments {
    void* volatile section;
};
static_assert(sizeof(SolidSectionDetachArguments) == 4);

namespace {

struct __attribute__((may_alias)) RingLink {
    RingLink* volatile next;
    RingLink* volatile previous;
};
struct __attribute__((may_alias)) SolidEntry {
    unsigned key;
    void* volatile solid;
};
struct __attribute__((may_alias)) Section {
    RingLink links;
    unsigned char unk_08[4];
    int count;
    unsigned char unk_10[0x64];
    SolidEntry* entries;
    unsigned char unk_78[8];
    containers::RingLinks unk_80;
    containers::RingLinks unk_88;
};
struct __attribute__((may_alias)) Solid {
    unsigned char unk_00[0x88];
    RingLink references;
};
struct __attribute__((may_alias)) SolidReference {
    RingLink links;
    volatile unsigned key;
    Solid* volatile target;
};
static_assert(sizeof(RingLink) == 8);
static_assert(sizeof(SolidEntry) == 8);
static_assert(offsetof(Section, count) == 0xc);
static_assert(offsetof(Section, entries) == 0x74);
static_assert(offsetof(Section, unk_80) == 0x80);
static_assert(offsetof(Section, unk_88) == 0x88);
static_assert(offsetof(Solid, references) == 0x88);
static_assert(offsetof(SolidReference, key) == 8);
static_assert(offsetof(SolidReference, target) == 0xc);

template<class T>
T& Image(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}
RingLink* Head(unsigned address) {
    return ::nfs::OpaqueAt<RingLink>(address);
}

RingLink* LoadedSections() {
    return ::nfs::Opaque(reinterpret_cast<RingLink*>(SolidSectionRegistry::LoadedSectionHead()));
}

void NFS_THISCALL ReleaseSectionMembers(Section* section) {
    section->unk_88.ClearPooled();
    section->unk_80.ClearPooled();
}

void NFS_THISCALL ReleaseSections(RingLink* head) {
    for (RingLink* link = head->next; link != head; link = head->next) {
        RingLink* const previous = link->previous;
        RingLink* const next = link->next;
        previous->next = next;
        next->previous = previous;
        ReleaseSectionMembers(reinterpret_cast<Section*>(link));
        memory::runtime::Release(link);
    }
}

void ReleaseLoadedSections() { ReleaseSections(LoadedSections()); }

int InitializeLoadedSections() {
    RingLink* const head = LoadedSections();
    head->next = head;
    head->previous = head;
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseLoadedSections);
}
void Unlink(RingLink* node) {
    RingLink* const next = node->next;
    RingLink* const previous = node->previous;
    ::nfs::StoreWord(previous, 0, next);
    ::nfs::StoreWord(next, 4, previous);
}
void Append(RingLink* head, RingLink* node) {
    RingLink* const tail = head->previous;
    ::nfs::StoreWord(tail, 0, node);
    ::nfs::StoreWord(head, 4, node);
    ::nfs::StoreWord(node, 4, tail);
    ::nfs::StoreWord(node, 0, head);
}
void PromoteSection(RingLink* node, RingLink* head) {
    Unlink(node);
    RingLink* const first = head->next;
    ::nfs::StoreWord(head, 0, node);
    ::nfs::StoreWord(first, 4, node);
    ::nfs::StoreWord(node, 4, head);
    ::nfs::StoreWord(node, 0, first);
}
SolidEntry* FindEntry(Section& section, unsigned key) {
    return static_cast<SolidEntry*>(
        ::nfs::file::SortedRecordTable::FindFirst(
            key, section.entries, section.count, 0, 8));
}
void RestoreRecordedTargets() {
    RingLink* const relocated = Head(NFS_AT_INT(bss_009175D0));
    // Every publication may change the head: drain its current first node.
    for (RingLink* node = relocated->next; node != relocated;
         node = relocated->next) {
        Unlink(node);
        Solid* const target = reinterpret_cast<SolidReference*>(node)->target;
        Append(&target->references, node);
    }
}
void ResolvePending(void* section) {
    RingLink* const pending = Head(static_cast<int>(NFS_ADDR(::nfs::render::PendingSolidResourceStorage().pendingModels)));
    for (RingLink* node = pending->next; node != pending;) {
        RingLink* const next = node->next;
        auto& reference = *reinterpret_cast<SolidReference*>(node);
        const unsigned key = reference.key;
        if (key != 0) {
            auto* const answer = static_cast<Solid*>(SolidSectionRegistry::Find(key, section));
            // Lookup can alter rings and this reference. Read its current key,
            // remembered target and unlink links after that call.
            if (reference.key != 0 && answer != reference.target) {
                Unlink(node);
                Append(answer != nullptr ? &answer->references : pending, node);
                ::nfs::StoreWord(&reference, 0xc, answer);
            }
        }
        node = next;
    }
}
void AccumulateRebindTime(unsigned started, unsigned ended) {
    const long double spent = ::nfs::time::TickerDifference_45ce70(started, ended);
    RecordSolidOperation({Image<volatile float>(NFS_AT_INT(bss_00915FBC)),
                          Image<volatile float>(NFS_AT_INT(bss_00915FC4)),
                          Image<volatile float>(NFS_AT_INT(bss_00915FC8)),
                          Image<volatile float>(NFS_AT_INT(bss_00915FCC)),
                          Image<volatile unsigned>(NFS_AT_INT(bss_00915FD0))}, spent, false);
}

// The unload lookup observes only this byte, key and reference ring.
struct __attribute__((may_alias)) DetachingSolid {
    unsigned char unk_00[0xf];
    volatile unsigned char flags;
    volatile unsigned key;
    unsigned char unk_14[0x74];
    RingLink references;
};
static_assert(offsetof(DetachingSolid, flags) == 0xf);
static_assert(offsetof(DetachingSolid, key) == 0x10);
static_assert(offsetof(DetachingSolid, references) == 0x88);
RingLink* ReferenceRing(void* section) {
    return ::nfs::OpaqueAt<RingLink>(reinterpret_cast<unsigned>(section) + 0x88u);
}
void DetachUnlink(RingLink* node) {
    RingLink* const next = node->next;
    RingLink* const previous = node->previous;
    previous->next = next;
    next->previous = previous;
}
void DetachAppend(RingLink* head, RingLink* node) {
    RingLink* const tail = head->previous;
    tail->next = node;
    head->previous = node;
    node->previous = tail;
    node->next = head;
}
void RelocateReferences(void* section) {
    RingLink* const source = ReferenceRing(section);
    RingLink* const relocated = Head(NFS_AT_INT(bss_009175D0));
    while (source->next != source) {
        RingLink* const node = source->next;
        DetachUnlink(node);
        DetachAppend(relocated, node);
        // The relocation offset can alias any preceding ring publication.
        const unsigned offset = Image<volatile unsigned>(NFS_AT_INT(bss_00925860));
        reinterpret_cast<SolidReference*>(node)->target =
            reinterpret_cast<Solid*>(reinterpret_cast<unsigned>(section) + offset);
    }
}
void ReassignDetachedReferences(void* section) {
    RingLink* const source = ReferenceRing(section);
    if (source->next == source) return;
    auto& fields = *::nfs::Opaque(static_cast<DetachingSolid*>(section));
    Solid* target = nullptr;
    if ((fields.flags & 1u) != 0)
        target = static_cast<Solid*>(SolidSectionRegistry::Find(fields.key, nullptr));
    RingLink* const pending = Head(static_cast<int>(NFS_ADDR(::nfs::render::PendingSolidResourceStorage().pendingModels)));
    // A skipped first node intentionally remains the first node on the next
    // turn, just as at native 506C24; do not invent forward progress here.
    while (source->next != source) {
        RingLink* const node = source->next;
        auto& reference = *reinterpret_cast<SolidReference*>(node);
        if (reference.key != 0 && reference.target != target) {
            DetachUnlink(node);
            DetachAppend(target != nullptr ? ReferenceRing(target) : pending, node);
            reference.target = target;
        }
    }
}
void AccumulateDetachTime(unsigned started, unsigned ended) {
    const long double spent = ::nfs::time::TickerDifference_45ce70(started, ended);
    RecordSolidOperation({Image<volatile float>(NFS_AT_INT(bss_00915FC0)),
                          Image<volatile float>(NFS_AT_INT(bss_00915FC8)),
                          Image<volatile float>(NFS_AT_INT(bss_00915FC4)),
                          Image<volatile float>(NFS_AT_INT(bss_00915FCC)),
                          Image<volatile unsigned>(NFS_AT_INT(bss_00915FD4))}, spent, true);
}
}  // namespace

void* SolidSectionRegistry::Find(unsigned key, void* section) {
    if (*::nfs::Opaque(&ObjectPresence().buckets[BucketIndex(key)]) == 0)
        return nullptr;
    const unsigned started = ::nfs::time::ReadTicker();
    void* found = nullptr;
    if (section != nullptr) {
        SolidEntry* const entry = FindEntry(*static_cast<Section*>(section), key);
        if (entry != nullptr) found = entry->solid;
    } else {
        RingLink* const head = LoadedSections();
        for (RingLink* node = head->next; node != head; node = node->next) {
            if (node != nullptr) {
                SolidEntry* const entry = FindEntry(*reinterpret_cast<Section*>(node), key);
                if (entry != nullptr && entry->solid != nullptr) {
                    found = entry->solid;
                    PromoteSection(node, head);
                    break;
                }
            }
        }
    }
    const unsigned ended = ::nfs::time::ReadTicker();
    const long double elapsed = ::nfs::time::TickerDifference_45ce70(started, ended);
    RecordSolidLookup(Image<volatile float>(NFS_AT_INT(bss_00915FF0)), elapsed);
    return found;
}

void SolidSectionRegistry::RebindPendingReferences(void* section) {
    if (Image<unsigned>(NFS_AT_INT(bss_00925860)) != 0) {
        RestoreRecordedTargets();
        return;
    }
    const unsigned started = ::nfs::time::ReadTicker();
    ResolvePending(section);
    const unsigned ended = ::nfs::time::ReadTicker();
    AccumulateRebindTime(started, ended);
}

void SolidSectionRegistry::DetachReferences(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" :: "i"(&SolidSectionRegistry::DetachEntry));
}
void SolidSectionRegistry::DetachEntry(SolidSectionDetachArguments* arguments) {
    DetachBorrowed(*arguments);
}
void SolidSectionRegistry::DetachBorrowed(SolidSectionDetachArguments& arguments) {
    if (Image<volatile unsigned>(NFS_AT_INT(bss_00925860)) != 0) {
        RelocateReferences(arguments.section);
        return;
    }
    const unsigned started = ::nfs::time::ReadTicker();
    // Native 506BAD reads the caller's word only after the first ticker.
    ReassignDetachedReferences(arguments.section);
    const unsigned ended = ::nfs::time::ReadTicker();
    AccumulateDetachTime(started, ended);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x00506b50, nfs::file::SolidSectionRegistry::DetachReferences);
NFS_DIAGNOSTIC_CODE(0x00506b50, nfs::file::SolidSectionRegistry::DetachReferences);

NFS_BIND_CODE(0x00508310, nfs::file::ReleaseSectionMembers);
NFS_DIAGNOSTIC_CODE(0x00508310, nfs::file::ReleaseSectionMembers);
NFS_BIND_CODE(0x00509620, nfs::file::ReleaseSections);
NFS_DIAGNOSTIC_CODE(0x00509620, nfs::file::ReleaseSections);
NFS_BIND_CODE(0x00886000, nfs::file::InitializeLoadedSections);
NFS_DIAGNOSTIC_CODE(0x00886000, nfs::file::InitializeLoadedSections);
