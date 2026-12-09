#include "core/original_data/shared/text_tokens.h"
#include "game/file/archives/sorted_record_table.h"
#include "platform/debug_break.h"
#include "game/memory/runtime_memory.h"
#include "game/file/archives/stream_pack_registry.h"
#include "game/file/archives/stream_read_order.h"
#include "game/file/legacy/streampack.h"

#include <cstddef>
#include <cstdint>

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "game/file/original_data/objects.h"

namespace nfs::file {
namespace {

struct Link {
    Link* volatile next;
    Link* volatile previous;
};

// The loader's ring nodes are resource-pack prefixes. Callback-sensitive
// fields are volatile so each native load remains at its original boundary.
struct __attribute__((may_alias)) StreamPackRecord {
    Link* volatile next;
    Link* volatile previous;
    const char* name;
    uint16_t field_0c;
    volatile uint8_t loading;
    uint8_t unk_0f;
    void* request;
    uint32_t ready;
    uint32_t field_18;
    void* buffer;
    void* resource;
    void* volatile records;
    volatile int32_t record_count;
};

static_assert(sizeof(void*) == 4);
static_assert(offsetof(StreamPackRecord, name) == 0x08);
static_assert(offsetof(StreamPackRecord, loading) == 0x0e);
static_assert(offsetof(StreamPackRecord, records) == 0x24);
static_assert(offsetof(StreamPackRecord, record_count) == 0x28);
static_assert(sizeof(StreamPackRecord) == 0x2c);

// Registry reads these cells live across callback and allocator boundaries.
volatile StreamEntryPrefix& LiveEntry(StreamEntryPrefix* entry) {
    return *entry;
}

StreamEntryPrefix* FindEntryInRecords(unsigned key, void* records, int count) {
    return static_cast<StreamEntryPrefix*>(SortedRecordTable::FindFirst(
        key, records, count, offsetof(StreamEntryPrefix, key), sizeof(StreamEntryPrefix)));
}

// The allocator block stores candidates at 0x14-byte strides; the tail word
// caches record+4 for the sorting comparator.
struct __attribute__((may_alias)) CandidateNode {
    Link links;
    StreamPackRecord* volatile pack;
    StreamEntryPrefix* volatile record;
    volatile uint32_t order;
};
static_assert(sizeof(CandidateNode) == 0x14);
static_assert(offsetof(CandidateNode, pack) == 0x08);
static_assert(offsetof(CandidateNode, record) == 0x0c);
static_assert(offsetof(CandidateNode, order) == 0x10);

struct EstimateState {
    void* self;
    const unsigned* keys;
    int count;
    unsigned pool;
    unsigned report;
    unsigned missing = 0;
    unsigned missing_main = 0;
    void* scratch = nullptr;
    Link head{};
};


void Unlink(Link* node) {
    Link* const next = node->next;
    Link* const previous = node->previous;
    previous->next = next;
    next->previous = previous;
}

void PushFront(Link* head, Link* node) {
    Link* const first = head->next;
    head->next = node;
    first->previous = node;
    node->previous = head;
    node->next = first;
}

Link* RingHead(StreamPackLoader* loader) {
    return reinterpret_cast<Link*>(&loader->packs);
}

void DestroyCandidateRing(void* payload) {
    auto& state = *static_cast<EstimateState*>(payload);
    Link* const head = &state.head;
    for (Link* node = head->next; node != head; node = head->next) {
        Link* const next = node->next;
        Link* const previous = node->previous;
        previous->next = next;
        next->previous = previous;
        ::nfs::memory::runtime::Release(node);
    }
}

void CollectCandidates(EstimateState& state) {
    Link* const head = &state.head;
    auto* cursor = static_cast<unsigned char*>(state.scratch);
    for (int index = 0; index < state.count; ++index) {
        const unsigned key = state.keys[index];
        auto* const pack = static_cast<StreamPackRecord*>(
            StreamPackRegistry::FindByKeyThenPromote(state.self, key));
        if (pack == nullptr) continue;
        if (pack->loading != 0) continue;
        void* const records = pack->records;
        if (records == nullptr) continue;
        StreamEntryPrefix* const record = FindEntryInRecords(key, records, pack->record_count);
        if (record == nullptr) continue;

        auto* const node = reinterpret_cast<CandidateNode*>(cursor);
        const unsigned order = LiveEntry(record).order;
        node->record = record;
        node->order = order;
        node->pack = pack;
        Link* const last = head->previous;
        last->next = &node->links;
        head->previous = &node->links;
        node->links.previous = last;
        node->links.next = head;
        cursor += 0x14u;
    }
}

void ReserveUnpacked(EstimateState& state, StreamPackLoader* loader) {
    Link* const head = &state.head;
    unsigned seen = 0;
    for (Link* link = head->next; link != head; link = link->next) {
        auto* const node = reinterpret_cast<CandidateNode*>(link);
        StreamEntryPrefix* const record = node->record;
        const uint16_t references = LiveEntry(record).references;
        const unsigned key = LiveEntry(record).key;
        if (references != 0) continue;
        const uint8_t marks = LiveEntry(record).flags;
        if ((marks & 0x10u) != 0) continue;
        StreamPackRecord* const pack = node->pack;
        if (key == seen) continue;
        seen = key;

        const char* const suffix =
            (marks & 0x1u) != 0
                ? reinterpret_cast<const char*>(NFS_AT(rdata_00899DF0))
                : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
        char name[0x80];
        ::nfs::str::Format(
            name, reinterpret_cast<const char*>(NFS_AT(joinedNamesFormat)),
            pack->name, suffix);

        const unsigned loader_alignment = loader->configuration.alignment;
        const unsigned byte_count = LiveEntry(record).byte_count;
        const unsigned want = byte_count + loader_alignment;
        const uint8_t current_marks = LiveEntry(record).flags;
        unsigned flags = 0x2000u;
        if ((current_marks & 0x1u) != 0) {
            flags = 0x2040u;
        } else if (state.pool != 0) {
            flags = (state.pool & 0xfu) | 0x2000u;
        }

        const unsigned largest = memory::HeapLargestFreeBlock(flags);
        if (static_cast<int>(largest) > static_cast<int>(want)) {
            LiveEntry(record).data = memory::HeapAlloc(want, flags);
        } else {
            if ((flags & 0xfu) == 0) state.missing_main += want;
            state.missing += want;
        }
    }
}

void ReservePacked(EstimateState& state, StreamPackLoader* loader) {
    Link* const head = &state.head;
    unsigned seen = 0;
    for (Link* link = head->next; link != head; link = link->next) {
        auto* const node = reinterpret_cast<CandidateNode*>(link);
        StreamEntryPrefix* const record = node->record;
        const uint16_t references = LiveEntry(record).references;
        const unsigned key = LiveEntry(record).key;
        if (references != 0) continue;
        const uint8_t marks = LiveEntry(record).flags;
        if ((marks & 0x10u) != 0) continue;
        StreamPackRecord* const pack = node->pack;
        if (key == seen) continue;
        seen = key;
        if ((marks & 0x1u) == 0) continue;

        char name[0x80];
        ::nfs::str::Format(
            name, reinterpret_cast<const char*>(NFS_AT(singleStringFormat)),
            pack->name);

        const unsigned loader_alignment = loader->configuration.alignment;
        const unsigned byte_count = record->field_0C;
        const unsigned want = byte_count + loader_alignment;
        unsigned flags = 0x2000u;
        if (state.pool != 0) {
            flags = (state.pool & 0xfu) | 0x2000u;
        }

        void* const reserved = LiveEntry(record).data;
        LiveEntry(record).data = nullptr;
        const unsigned largest = memory::HeapLargestFreeBlock(flags);
        if (static_cast<int>(largest) > static_cast<int>(want)) {
            LiveEntry(record).data = memory::HeapAlloc(want, flags);
        } else {
            state.missing += want;
            if ((flags & 0xfu) == 0) state.missing_main += want;
        }
        if (reserved != nullptr) memory::HeapFree(reserved);
    }
}

void ReleaseReservations(EstimateState& state) {
    Link* const head = &state.head;
    unsigned seen = 0;
    for (Link* link = head->next; link != head; link = link->next) {
        auto* const node = reinterpret_cast<CandidateNode*>(link);
        StreamEntryPrefix* const record = node->record;
        const uint16_t references = LiveEntry(record).references;
        const unsigned key = LiveEntry(record).key;
        if (references != 0) continue;
        const uint8_t marks = LiveEntry(record).flags;
        if ((marks & 0x10u) != 0) continue;
        if (key == seen) continue;
        seen = key;

        void* const reserved = LiveEntry(record).data;
        if (reserved != nullptr) {
            memory::HeapFree(reserved);
            LiveEntry(record).data = nullptr;
        }
    }
}

void EstimateBody(void* payload) {
    auto& state = *static_cast<EstimateState*>(payload);
    auto* const loader = static_cast<StreamPackLoader*>(state.self);
    Link* const head = &state.head;
    head->next = head;
    head->previous = head;

    state.scratch = memory::HeapAlloc(static_cast<unsigned>(state.count) * 0x14u,
                                      0x40u);
    CollectCandidates(state);
    StreamReadOrder::Sort(head);
    ReserveUnpacked(state, loader);
    ReservePacked(state, loader);
    ReleaseReservations(state);

    // Normal execution gives the block back before reporting and list cleanup.
    head->next = head;
    head->previous = head;
    memory::HeapFree(state.scratch);
    state.scratch = nullptr;

    if ((state.report & 0xffu) != 0 && state.missing_main != 0) {
        ::nfs::platform::BreakIntoDebugger();
    }

    for (Link* node = head->next; node != head; node = head->next) {
        Link* const next = node->next;
        Link* const previous = node->previous;
        previous->next = next;
        next->previous = previous;
        ::nfs::memory::runtime::Release(node);
    }
}

}  // namespace

StreamEntryPrefix* NFS_THISCALL StreamPackRegistry::FindEnabledRecordByKey(
        void* self, unsigned key) {
    Link* const head = RingHead(static_cast<StreamPackLoader*>(self));
    Link* node = head->next;
    if (node == head) return nullptr;
    const unsigned heldKey = Opaque(key);
    do {
        auto* const pack = reinterpret_cast<StreamPackRecord*>(node);
        if (pack->loading == 0) {
            void* const records = pack->records;
            if (records != nullptr) {
                const int count = pack->record_count;
                auto* const found = FindEntryInRecords(heldKey, records, count);
                if (found != nullptr) return found;
            }
        }
        node = node->next;
    } while (node != head);
    return nullptr;
}

void* NFS_THISCALL StreamPackRegistry::FindByNameThenPromote(
    void* self, const char* name) {
    auto* const loader = static_cast<StreamPackLoader*>(self);
    Link* const head = RingHead(loader);
    for (Link* node = head->next; node != head; node = node->next) {
        auto* const pack = reinterpret_cast<StreamPackRecord*>(node);
        if (::nfs::str::Compare(name, pack->name) == 0) {
            Unlink(node);
            PushFront(head, node);
            return node;
        }
    }
    return nullptr;
}

void* NFS_THISCALL StreamPackRegistry::FindByKeyThenPromote(void* self,
                                                            unsigned key) {
    auto* const loader = static_cast<StreamPackLoader*>(self);
    Link* const head = RingHead(loader);
    for (Link* node = head->next; node != head; node = node->next) {
        auto* const pack = reinterpret_cast<StreamPackRecord*>(node);
        if (pack->loading != 0) continue;
        void* const records = pack->records;
        if (records == nullptr) continue;
        const int record_count = pack->record_count;
        if (FindEntryInRecords(key, records, record_count) != nullptr) {
            Unlink(node);
            PushFront(head, node);
            return node;
        }
    }
    return nullptr;
}

int NFS_THISCALL StreamPackRegistry::HasRecord(void* self, unsigned key) {
    auto* const pack = static_cast<StreamPackRecord*>(
        FindByKeyThenPromote(self, key));
    if (pack == nullptr) return 0;
    if (pack->loading != 0) return 0;
    void* const records = pack->records;
    if (records == nullptr) return 0;
    StreamEntryPrefix* const record = FindEntryInRecords(key, records, pack->record_count);
    if (record == nullptr) return 0;
    if (LiveEntry(record).data == nullptr) return 0;
    return 1;
}

unsigned NFS_THISCALL StreamPackRegistry::EstimateMemory(
    void* self, const unsigned* keys, int count, unsigned pool, unsigned report) {
    EstimateState state{self, keys, count, pool, report};
    state.head.next = &state.head;
    state.head.previous = &state.head;
    ::nfs::platform::RunWithRuntimeCleanup(EstimateBody, DestroyCandidateRing,
                                          &state);
    return state.missing;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00500b00, nfs::file::StreamPackRegistry::FindByNameThenPromote);
NFS_DIAGNOSTIC_CODE(0x00500b00, nfs::file::StreamPackRegistry::FindByNameThenPromote);
NFS_BIND_CODE(0x00500b50, nfs::file::StreamPackRegistry::FindByKeyThenPromote);
NFS_DIAGNOSTIC_CODE(0x00500b50, nfs::file::StreamPackRegistry::FindByKeyThenPromote);
NFS_BIND_CODE(0x00500ef0, nfs::file::StreamPackRegistry::HasRecord);
NFS_DIAGNOSTIC_CODE(0x00500ef0, nfs::file::StreamPackRegistry::HasRecord);
NFS_BIND_CODE(0x005087a0, nfs::file::StreamPackRegistry::EstimateMemory);
NFS_DIAGNOSTIC_CODE(0x005087a0, nfs::file::StreamPackRegistry::EstimateMemory);
