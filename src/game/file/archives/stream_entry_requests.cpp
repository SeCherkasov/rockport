#include "game/file/archives/archive_resource_storage.h"
#include "game/file/archives/sorted_record_table.h"
#include "game/file/archives/object_package.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/memory/runtime_memory.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/file/async/deferred_callback_queue.h"
#include "game/file/archives/stream_entry_transfer.h"
#include "game/file/archives/stream_request_slots.h"
#include "game/file/archives/stream_read_order.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/file/archives/stream_pack_registry.h"
#include "game/file/legacy/streampack.h"
#include "platform/runtime_cleanup.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstdlib>
#include <limits>

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
unsigned HeapLargestFreeBlock(unsigned flags);
void* HeapAlloc(unsigned size, unsigned flags);
void HeapFree(void* block);
}
namespace nfs::file {
constinit StreamingRequestSlotTable detail::streamingRequestSlots{};

// These are the original five incoming words, not a copied argument bundle.
// Providers may alias them through the key array or the request table.
struct __attribute__((may_alias)) StreamEntryRequestArguments {
    const unsigned* volatile keys;
    volatile int count;
    StreamingSlotDoneFn* volatile done;
    void* volatile context;
    volatile int flag;
};
static_assert(sizeof(StreamEntryRequestArguments) == 0x14);
static_assert(offsetof(StreamEntryRequestArguments, count) == 4);
static_assert(offsetof(StreamEntryRequestArguments, flag) == 0x10);

namespace {

template<class T> volatile T& Image(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

struct __attribute__((may_alias)) PairLink {
    PairLink* next;
    PairLink* previous;
};
struct __attribute__((may_alias)) EntryPair {
    PairLink links;
    StreamPackPrefix* pack;
    StreamEntryPrefix* record;
    unsigned order;
};
static_assert(sizeof(EntryPair) == 0x14);
static_assert(offsetof(EntryPair, pack) == 8);
static_assert(offsetof(EntryPair, record) == 0xc);
static_assert(offsetof(EntryPair, order) == 0x10);

volatile PairLink& Links(PairLink* link) { return *link; }
volatile StreamingRequestSlot& Slot(StreamingRequestSlot* slot) { return *slot; }

struct RequestWorklist {
    void* loader;
    StreamEntryRequestArguments* arguments;
    StreamingRequestSlot* request;
    PairLink head;
    void* block;
};

void ResetHead(PairLink& head) {
    Links(&head).next = &head;
    Links(&head).previous = &head;
}

// Existing runtime policy: invalid spans and exhausted slots cannot report
// failure through this void API. These aborts are not native equivalence claims.
void ValidateCurrentSpanPolicy(StreamEntryRequestArguments& arguments) {
    const int count = arguments.count;
    if (count < 0 || static_cast<unsigned>(count) >
                         std::numeric_limits<unsigned>::max() / sizeof(EntryPair) ||
        (count != 0 && arguments.keys == nullptr)) {
        std::abort();
    }
}

StreamingRequestSlot* ClaimRequest(void* loader, StreamEntryRequestArguments& arguments) {
    auto* request = Opaque(&StreamingRequestSlots()[0]);
    for (unsigned remaining = kStreamingRequestSlotCount;
         Slot(request).busy != 0; ++request) {
        if (--remaining == 0) std::abort();
    }
    Slot(request).owner = loader;
    Slot(request).busy = 1;
    const unsigned char flag =
        *reinterpret_cast<volatile const unsigned char*>(&arguments.flag);
    StreamingSlotDoneFn* const done = arguments.done;
    void* const context = arguments.context;
    Slot(request).flag = flag;
    Slot(request).done = done;
    Slot(request).context = context;
    return request;
}

void ReleaseIdleSlotPolicy(StreamingRequestSlot* request) {
    // Current policy releases callback-free idle requests too, unlike native.
    Slot(request).busy = 0;
    Slot(request).done = nullptr;
    Slot(request).context = nullptr;
    Slot(request).owner = nullptr;
}

void AllocationFailurePolicy(StreamingRequestSlot* request) {
    Slot(request).busy = 0;
    Slot(request).outstanding = 0;
    Slot(request).done = nullptr;
    Slot(request).context = nullptr;
    Slot(request).owner = nullptr;
    std::abort();
}

void AppendPair(PairLink& head, EntryPair& pair, StreamPackPrefix* pack,
                StreamEntryPrefix* record) {
    const unsigned order = reinterpret_cast<volatile StreamEntryPrefix*>(record)->order;
    volatile EntryPair& fields = pair;
    fields.record = record;
    fields.order = order;
    fields.pack = pack;
    PairLink* const tail = Links(&head).previous;
    Links(tail).next = &pair.links;
    Links(&head).previous = &pair.links;
    Links(&pair.links).previous = tail;
    Links(&pair.links).next = &head;
}

void GatherEligiblePairs(RequestWorklist& work, int initialCount) {
    if (initialCount <= 0) return;
    unsigned cursor = reinterpret_cast<unsigned>(work.block);
    unsigned index = 0;
    do {
        const unsigned* const keys = work.arguments->keys;
        const unsigned key = Image<unsigned>(reinterpret_cast<unsigned>(keys) + index * 4u);
        auto* const pack = static_cast<StreamPackPrefix*>(
            StreamPackRegistry::FindByKeyThenPromote(work.loader, key));
        if (pack != nullptr && reinterpret_cast<volatile StreamPackPrefix*>(pack)->loading == 0) {
            void* const records = reinterpret_cast<volatile StreamPackPrefix*>(pack)->records;
            if (records != nullptr) {
                const int count = reinterpret_cast<volatile StreamPackPrefix*>(pack)->record_count;
                auto* const record = static_cast<StreamEntryPrefix*>(
                    SortedRecordTable::FindFirst(key, records, count, 0u, 0x18u));
                if (record != nullptr) {
                    AppendPair(work.head, *reinterpret_cast<EntryPair*>(cursor), pack, record);
                    cursor += sizeof(EntryPair);
                }
            }
        }
        ++index;
    } while (static_cast<int>(index) < work.arguments->count);
}

void SortByRecordOrder(RequestWorklist& work) {
    // The whole incoming flag is reread here; the slot holds only its low byte.
    if (work.arguments->flag == 0) memory::HeapLargestFreeBlock(0u);
    StreamReadOrder::Sort(&work.head);
}

void SubmitReads(RequestWorklist& work) {
    PairLink* node = Links(&work.head).next;
    while (node != &work.head) {
        auto* const pair = reinterpret_cast<volatile EntryPair*>(node);
        StreamEntryPrefix* const record = pair->record;
        StreamPackPrefix* const pack = pair->pack;
        StreamEntryTransfer::Begin(work.loader, work.request, pack, record);
        node = Links(node).next;
    }
}

void CompleteIfIdle(RequestWorklist& work) {
    if (Slot(work.request).outstanding != 0) return;
    StreamingSlotDoneFn* const done = work.arguments->done;
    void* const context = done != nullptr ? work.arguments->context : nullptr;
    ReleaseIdleSlotPolicy(work.request);
    if (done != nullptr) DeferredFileCallbackQueue::Enqueue(
        reinterpret_cast<DeferredFileCallback*>(done), reinterpret_cast<unsigned>(context));
}

void DestroyWorklist(void* payload) {
    auto& work = *static_cast<RequestWorklist*>(payload);
    // Native state0 owns the ring destructor only, not a HeapFree action for
    // the block. After a normal submission the head has already been reset.
    PairLink* node = Links(&work.head).next;
    while (node != &work.head) {
        PairLink* const next = Links(node).next;
        PairLink* const previous = Links(node).previous;
        Links(previous).next = next;
        Links(next).previous = previous;
        ::nfs::memory::runtime::Release(node);
        node = Links(&work.head).next;
    }
}

void RunSubmission(void* payload) {
    auto& work = *static_cast<RequestWorklist*>(payload);
    const int initialCount = work.arguments->count;
    work.block = memory::HeapAlloc(static_cast<unsigned>(initialCount) * sizeof(EntryPair), 0x40u);
    if (initialCount != 0 && work.block == nullptr) AllocationFailurePolicy(work.request);
    GatherEligiblePairs(work, initialCount);
    SortByRecordOrder(work);
    SubmitReads(work);
    ResetHead(work.head);
    memory::HeapFree(work.block);
    CompleteIfIdle(work);
}

}  // namespace

void StreamEntryRequests::Initialize() {
    ZeroWordsBlock(Opaque(static_cast<void*>(StreamingRequestSlots())),
                   kStreamingRequestSlotCount * (sizeof(StreamingRequestSlot) / sizeof(unsigned)));
    void* const pool = memory::OpenNamedPool_4662e0(
        0x44u, 0x40u, OpaqueAt<const char>(NFS_AT(rdata_00899D28)), 0u);
    static_cast<memory::SlotPool* volatile&>(StreamingPackPoolSlot()) =
        static_cast<memory::SlotPool*>(pool);
}

void StreamEntryRequests::InitializeSolids() {
    Image<unsigned>(NFS_AT_INT(bss_00915180)) = 0;
    ObjectPackage::ResetStatistics();
    Initialize();
}

void StreamEntryRequests::Load(void*, const unsigned*, int, StreamingSlotDoneFn*, void*, int) {
    asm volatile(".cfi_def_cfa %%esp,4\n\tlea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret $20"
                 :: "i"(&StreamEntryRequests::LoadEntry));
}

void StreamEntryRequests::LoadEntry(void* loader, StreamEntryRequestArguments* arguments) {
    ValidateCurrentSpanPolicy(*arguments);
    StreamingRequestSlot* const request = ClaimRequest(loader, *arguments);
    RequestWorklist work{loader, arguments, request, {}, nullptr};
    ResetHead(work.head);
    platform::RunWithRuntimeCleanup(RunSubmission, DestroyWorklist, &work);
}

void StreamEntryRequests::LoadOne(void*, unsigned, StreamingSlotDoneFn*, void*, int) {
    // Push the address of the caller's key cell, preserving ECX and ret16.
    asm volatile(".cfi_def_cfa %%esp,4\n\tmov 16(%%esp),%%eax\n\t"
                 "mov 12(%%esp),%%edx\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tmov 12(%%esp),%%eax\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $1\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "lea 20(%%esp),%%edx\n\tpush %%edx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -20\n\tret $16"
                 :: "i"(&StreamEntryRequests::Load));
}

void StreamEntryRequests::LoadSolids(const unsigned* keys, int count,
                                    StreamingSlotDoneFn* done, void* context, int flag) {
    Load(StreamPackLoaderState::Solid(), keys, count, done, context, flag);
}

void StreamEntryRequests::LoadTextures(const unsigned* keys, int count,
                                      StreamingSlotDoneFn* done, void* context, int flag) {
    Load(StreamPackLoaderState::Texture(), keys, count, done, context, flag);
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00508560, nfs::file::StreamEntryRequests::Load);
NFS_DIAGNOSTIC_CODE(0x00508560, nfs::file::StreamEntryRequests::Load);
NFS_BIND_CODE(0x00508780, nfs::file::StreamEntryRequests::LoadOne);
NFS_DIAGNOSTIC_CODE(0x00508780, nfs::file::StreamEntryRequests::LoadOne);
NFS_BIND_CODE(0x00508ae0, nfs::file::StreamEntryRequests::LoadSolids);
NFS_DIAGNOSTIC_CODE(0x00508ae0, nfs::file::StreamEntryRequests::LoadSolids);
NFS_BIND_CODE(0x00508b10, nfs::file::StreamEntryRequests::LoadTextures);
NFS_DIAGNOSTIC_CODE(0x00508b10, nfs::file::StreamEntryRequests::LoadTextures);
