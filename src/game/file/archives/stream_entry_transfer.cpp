#include "core/original_data/shared/text_tokens.h"
#include "game/file/storage_alignment.h"
#include "game/file/archives/compressed_block_format.h"
#include "game/file/archives/stream_entry_transfer.h"

#include "game/file/archives/block_decompression.h"
#include "game/file/archives/archive_decode_cohort.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/file/archives/stream_pack_registry.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/file/async/queued_file_service.h"
#include "game/memory/heap/general_heap.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstdio>
#include <cstdlib>
#include <limits>

namespace nfs::memory {
void HeapFree(void* block);
void* HeapAlloc(unsigned size, unsigned flags);
}
namespace nfs::file {
struct __attribute__((may_alias)) StreamEntryCompletionArguments {
    StreamEntryPrefix* volatile entry;
    volatile int verdict;
    StreamingRequestSlot* volatile request;
};
static_assert(sizeof(StreamEntryCompletionArguments) == 0x0c);
static_assert(offsetof(StreamEntryCompletionArguments, verdict) == 4);
static_assert(offsetof(StreamEntryCompletionArguments, request) == 8);

namespace {

template<class T> volatile T& Borrow(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        reinterpret_cast<unsigned>(Opaque(base)) + offset);
}

using Delivery = void(void* block, StreamEntryPrefix* entry, StreamPackPrefix* pack);

// These are access views over the existing loader/pack/entry layouts, not
// independently allocated objects or competing storage definitions.
struct LoaderView {
    void* address;
    unsigned Alignment() const { return Borrow<unsigned>(address, 0); }
    Delivery* Deliver() const { return Borrow<Delivery*>(address, 4); }
};

struct EntryView {
    StreamEntryPrefix* address;
    unsigned Key() const { return Borrow<unsigned>(address, offsetof(StreamEntryPrefix, key)); }
    unsigned SourceOffset() const { return Borrow<unsigned>(address, offsetof(StreamEntryPrefix, order)); }
    unsigned Bytes() const { return Borrow<unsigned>(address, offsetof(StreamEntryPrefix, byte_count)); }
    int UnpackedBytes() const { return Borrow<int>(address, offsetof(StreamEntryPrefix, field_0C)); }
    volatile unsigned char& Flags() const { return Borrow<unsigned char>(address, offsetof(StreamEntryPrefix, flags)); }
    volatile unsigned short& References() const { return Borrow<unsigned short>(address, offsetof(StreamEntryPrefix, references)); }
    void* volatile& Data() const { return Borrow<void*>(address, offsetof(StreamEntryPrefix, data)); }
};

struct PackView {
    StreamPackPrefix* address;
    const char* Name() const { return Borrow<const char*>(address, offsetof(StreamPackPrefix, name)); }
    volatile unsigned& Pending() const { return Borrow<unsigned>(address, offsetof(StreamPackPrefix, pending)); }
};

volatile StreamingRequestSlot& Slot(StreamingRequestSlot* slot) { return *slot; }
int Pool(StreamingRequestSlot* slot) { return Borrow<signed char>(slot, 0); }

void AccountTransfer(void* owner, EntryView entry) {
    const unsigned count = Borrow<unsigned>(owner, 0x30);
    const unsigned bytes = Borrow<unsigned>(owner, 0x34);
    Borrow<unsigned>(owner, 0x30) = count + 1u;
    Borrow<unsigned>(owner, 0x34) = bytes + entry.Bytes();
}

struct ReadGeometry {
    unsigned alignment;
    int bytes;
    unsigned Needed() const { return static_cast<unsigned>(bytes) + alignment; }
};

void RequireGeometryPolicy(ReadGeometry geometry) {
    if (geometry.alignment == 0u ||
        (geometry.alignment & (geometry.alignment - 1u)) != 0u ||
        geometry.alignment > static_cast<unsigned>(std::numeric_limits<int>::max()) ||
        geometry.bytes < 0 || static_cast<unsigned>(geometry.bytes) >
            static_cast<unsigned>(std::numeric_limits<int>::max()) - geometry.alignment) {
        std::abort();
    }
}

bool CannotAlign(unsigned address, unsigned alignment) {
    return address > 0xffffffffu - (alignment - 1u);
}

bool CreditsAtLimit(StreamingRequestSlot* request, PackView pack) {
    return Slot(request).outstanding == 0xffffu || pack.Pending() == 0xffffffffu;
}

void RequireLiveCreditsPolicy(StreamingRequestSlot* request, PackView pack) {
    if (Slot(request).outstanding == 0u ||
        (pack.address != nullptr && pack.Pending() == 0u)) std::abort();
}

unsigned AllocationFlags(int pool, unsigned initialFlags, unsigned needed, bool weigh) {
    if (weigh && pool != 0) {
        // Both retail allocation branches compare the full result as signed.
        const int largest = static_cast<int>(
            memory::GeneralHeap::LargestFreeBlock(static_cast<unsigned>(pool)));
        if (largest > static_cast<int>(needed)) {
            initialFlags |= static_cast<unsigned>(pool) & 0xfu;
        } else {
            memory::GeneralHeap::FindPoolByName(
                reinterpret_cast<const char*>(NFS_AT(rdata_00899D40)));
        }
    }
    return initialFlags;
}

void PostNewRead(LoaderView loader, StreamingRequestSlot* request,
                 PackView pack, EntryView entry, unsigned char initialFlags) {
    ArchiveDecodeCohort::CancelOwner(entry.address);
    // Current policy holds validated geometry across the diagnostic/allocation
    // callbacks, then rejects changes before publishing any read.
    const ReadGeometry geometry{loader.Alignment(), static_cast<int>(entry.Bytes())};
    RequireGeometryPolicy(geometry);
    if (CreditsAtLimit(request, pack)) std::abort();
    char name[0x80];
    std::snprintf(name, sizeof name, reinterpret_cast<const char*>(NFS_AT(joinedNamesFormat)),
        pack.Name(), reinterpret_cast<const char*>((initialFlags & 1u) != 0
            ? NFS_AT(rdata_00899DF0) : NFS_AT(sharedZeroSentinel)));

    const int pool = Pool(request);
    const bool compressed = (entry.Flags() & 1u) != 0;
    const bool weigh = !compressed ||
        pool == Borrow<int>(reinterpret_cast<void*>(NFS_AT(bss_00915FAC)), 0);
    const unsigned flags = AllocationFlags(pool, compressed ? 0x2040u : 0x2000u,
                                            geometry.Needed(), weigh);
    void* const block = memory::HeapAlloc(geometry.Needed(), flags);
    if (block == nullptr) std::abort();
    if (loader.Alignment() != geometry.alignment ||
        static_cast<int>(entry.Bytes()) != geometry.bytes ||
        CannotAlign(reinterpret_cast<unsigned>(block), geometry.alignment) ||
        entry.References() == 0xffffu || CreditsAtLimit(request, pack)) {
        memory::HeapFree(block);
        std::abort();
    }

    entry.References() = static_cast<unsigned short>(entry.References() + 1u);
    entry.Data() = block;
    pack.Pending() = pack.Pending() + 1u;
    Slot(request).outstanding = static_cast<unsigned short>(Slot(request).outstanding + 1u);
    const unsigned char liveFlags = entry.Flags();
    const unsigned bytes = entry.Bytes();
    entry.Flags() = liveFlags | 0x10u;
    const unsigned alignment = loader.Alignment();
    const unsigned offset = entry.SourceOffset();
    const char* const file = pack.Name();
    void* const data = entry.Data();
    QueuedFileService::QueueWithExtra(
        reinterpret_cast<void*>(StorageAlignment::RoundUp(reinterpret_cast<unsigned>(data), alignment)),
        file, offset, bytes, reinterpret_cast<unsigned>(&StreamEntryTransfer::Complete), entry.address,
        reinterpret_cast<unsigned>(request), nullptr);
}

struct DecodeExpectation {
    unsigned bytes;
    bool exact;
};

DecodeExpectation InspectCompressionPolicy(const void* source, unsigned inputBytes,
                                           unsigned outputBytes) {
    if (inputBytes < CompressedBlockHeader::kSize) std::abort();
    const auto& header = *static_cast<const CompressedBlockHeader*>(source);
    const CompressedBlockTag tag = header.tag;
    const unsigned version = header.version;
    const unsigned unpacked = header.plainBytes;
    const unsigned packed = header.storedLength;
    switch (tag) {
    case CompressedBlockTag::Raw:
        if (version != CompressedBlockHeader::kVersion || unpacked > outputBytes ||
            unpacked > inputBytes - CompressedBlockHeader::kSize) std::abort();
        return {unpacked, true};
    case CompressedBlockTag::Huffman:
        if (version != CompressedBlockHeader::kVersion || unpacked > outputBytes ||
            packed > inputBytes - CompressedBlockHeader::kSize) std::abort();
        return {unpacked, true};
    case CompressedBlockTag::Jdlz:
        if (version != CompressedBlockHeader::kJdlzVersion || unpacked > outputBytes ||
            packed < CompressedBlockHeader::kJdlzPrefixBytes || packed > inputBytes) std::abort();
        return {unpacked, true};
    case CompressedBlockTag::Comp:
        if (packed < CompressedBlockHeader::kSize || packed > inputBytes) std::abort();
        if (header.formatWord == CompressedBlockHeader::kCompRawMode) {
            if (packed - CompressedBlockHeader::kSize > outputBytes) std::abort();
            return {packed - CompressedBlockHeader::kSize, true};
        }
        return {outputBytes, false};
    default:
        std::abort();
    }
}

struct PackedRead {
    ReadGeometry output;
    unsigned raw;
    unsigned aligned;
    unsigned inputBytes;
    // Compare the entire wire prefix after allocation, including unused fields.
    unsigned headerWords[4];
    DecodeExpectation expected;

    CompressedBlockTag Tag() const { return static_cast<CompressedBlockTag>(headerWords[0]); }
    unsigned StoredLength() const { return headerWords[3]; }
};
static_assert(sizeof(PackedRead::headerWords) == CompressedBlockHeader::kSize);

PackedRead CapturePackedReadPolicy(EntryView entry, unsigned alignment, unsigned raw,
                                  unsigned aligned, PackView pack) {
    const ReadGeometry output{alignment, entry.UnpackedBytes()};
    if (pack.address == nullptr) std::abort();
    RequireGeometryPolicy(output);
    const unsigned inputBytes = entry.Bytes();
    const auto* const header = reinterpret_cast<const unsigned*>(aligned);
    const DecodeExpectation expected = InspectCompressionPolicy(header, inputBytes,
                                                                 output.bytes);
    return {output, raw, aligned, inputBytes,
            {header[0], header[1], header[2], header[3]}, expected};
}

void RevalidatePackedReadPolicy(const PackedRead& read, LoaderView loader,
                                EntryView entry, void* fresh) {
    bool changed = loader.Alignment() != read.output.alignment ||
        entry.UnpackedBytes() != read.output.bytes || entry.Bytes() != read.inputBytes ||
        reinterpret_cast<unsigned>(entry.Data()) != read.raw ||
        CannotAlign(reinterpret_cast<unsigned>(fresh), read.output.alignment);
    const auto* const header = reinterpret_cast<const unsigned*>(read.aligned);
    for (unsigned word = 0; !changed && word < 4; ++word) changed = header[word] != read.headerWords[word];
    if (changed) { memory::HeapFree(fresh); std::abort(); }
    const DecodeExpectation live = InspectCompressionPolicy(header, read.inputBytes,
                                                             read.output.bytes);
    if (live.bytes != read.expected.bytes || live.exact != read.expected.exact) {
        memory::HeapFree(fresh);
        std::abort();
    }
}

unsigned DecodePackedRead(const PackedRead& read, unsigned destination) {
    const auto* const input = reinterpret_cast<const unsigned char*>(read.aligned);
    auto* const output = reinterpret_cast<unsigned char*>(destination);
    switch (read.Tag()) {
    case CompressedBlockTag::Comp:
        return CompDecoder::DecodeBounded(input, read.inputBytes, output, read.output.bytes);
    case CompressedBlockTag::Huffman:
        return static_cast<unsigned>(HuffmanDecoder::DecodeBounded(
            input + CompressedBlockHeader::kSize, read.StoredLength(), output, read.output.bytes));
    default:
        return static_cast<unsigned>(BlockDecompressor::Decode(input, output));
    }
}

unsigned UnpackRead(LoaderView loader, PackView pack, EntryView entry,
                     StreamEntryCompletionArguments& arguments, const PackedRead& read) {
    char name[0x80];
    std::snprintf(name, sizeof name, reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), pack.Name());
    // Native 500CA7 rereads the incoming request cell after formatting.
    const int pool = Pool(arguments.request);
    const unsigned flags = AllocationFlags(pool, 0x2000u, read.output.Needed(), true);
    void* const fresh = memory::HeapAlloc(read.output.Needed(), flags);
    if (fresh == nullptr) std::abort();
    RevalidatePackedReadPolicy(read, loader, entry, fresh);
    void* const packed = entry.Data();
    entry.Data() = fresh;
    const unsigned unpacked = StorageAlignment::RoundUp(reinterpret_cast<unsigned>(fresh), loader.Alignment());
    unsigned decoded = 0;
    if (!ArchiveDecodeCohort::Consume(entry.address, reinterpret_cast<const void*>(read.aligned),
            read.inputBytes, reinterpret_cast<void*>(unpacked), read.output.bytes, decoded))
        decoded = DecodePackedRead(read, unpacked);
    if ((read.expected.exact && decoded != read.expected.bytes) ||
        (!read.expected.exact && (decoded > read.expected.bytes ||
            (decoded == 0u && read.StoredLength() != CompressedBlockHeader::kSize)))) std::abort();
    memory::HeapFree(packed);
    return unpacked;
}

StreamingRequestSlot* DeliverRead(LoaderView loader, PackView pack, EntryView entry,
                                  StreamEntryCompletionArguments& arguments,
                                  unsigned char flags) {
    const unsigned alignment = loader.Alignment();
    const unsigned raw = reinterpret_cast<unsigned>(entry.Data());
    // Keep the current bounded geometry policy before reading the header.
    if (alignment == 0u || (alignment & (alignment - 1u)) != 0u ||
        alignment > static_cast<unsigned>(std::numeric_limits<int>::max()) ||
        raw == 0u || CannotAlign(raw, alignment)) std::abort();
    unsigned block = StorageAlignment::RoundUp(raw, alignment);
    if ((flags & 1u) != 0) {
        const PackedRead packed = CapturePackedReadPolicy(entry, alignment, raw, block, pack);
        block = UnpackRead(loader, pack, entry, arguments, packed);
    }
    loader.Deliver()(reinterpret_cast<void*>(block), entry.address, pack.address);
    // Native 500D2E restores request from the original cell after delivery.
    return arguments.request;
}

void FinishRequest(StreamingRequestSlot* request, PackView pack) {
    RequireLiveCreditsPolicy(request, pack);
    if (pack.address != nullptr) pack.Pending() = pack.Pending() - 1u;
    Slot(request).outstanding = static_cast<unsigned short>(Slot(request).outstanding - 1u);
    if (Slot(request).outstanding == 0) {
        StreamingSlotDoneFn* const done = Slot(request).done;
        if (done != nullptr) done(Slot(request).context);
        Slot(request).owner = nullptr;
        Slot(request).busy = 0;
        Slot(request).outstanding = 0;
        Slot(request).done = nullptr;
        Slot(request).context = nullptr;
    }
    StreamPackLifetime::RetireIfUnreferenced(pack.address);
}

}  // namespace

void StreamEntryTransfer::Begin(void* loader, StreamingRequestSlot* request,
                                StreamPackPrefix* pack, StreamEntryPrefix* record) {
    if (request == nullptr || pack == nullptr || record == nullptr) return;
    const EntryView entry{record};
    const unsigned short references = entry.References();
    if (references == 0xffffu) std::abort();
    if (references != 0) {
        entry.References() = static_cast<unsigned short>(references + 1u);
        return;
    }
    const unsigned char flags = entry.Flags();
    if ((flags & 0x10u) == 0) {
        PostNewRead({loader}, request, {pack}, entry, flags);
    } else {
        entry.Flags() = flags & 0xdfu;
        entry.References() = 1;
    }
    AccountTransfer(pack, entry);
}

void StreamEntryTransfer::Complete(StreamEntryPrefix*, int, StreamingRequestSlot*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&StreamEntryTransfer::CompleteEntry));
}

void StreamEntryTransfer::CompleteEntry(StreamEntryCompletionArguments* arguments) {
    StreamingRequestSlot* request = arguments->request;
    const EntryView entry{arguments->entry};
    if (entry.address == nullptr || request == nullptr || Slot(request).owner == nullptr) std::abort();
    const LoaderView loader{Slot(request).owner};
    const PackView pack{static_cast<StreamPackPrefix*>(
        StreamPackRegistry::FindByKeyThenPromote(loader.address, entry.Key()))};
    RequireLiveCreditsPolicy(request, pack);
    const unsigned char flags = entry.Flags();
    const int verdict = arguments->verdict;
    entry.Flags() = flags & 0xefu;
    if (verdict == 0) {
        AccountTransfer(loader.address, entry);
        const unsigned char liveFlags = entry.Flags();
        if ((liveFlags & 0x20u) != 0) {
            StreamPackEntryResidency::UnloadResidentData(loader.address, pack.address, entry.address);
            entry.Flags() = entry.Flags() & 0xdfu;
        } else {
            request = DeliverRead(loader, pack, entry, *arguments, liveFlags);
        }
    }
    ArchiveDecodeCohort::CancelOwner(entry.address);
    FinishRequest(request, pack);
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00500c10, nfs::file::StreamEntryTransfer::Complete);
NFS_DIAGNOSTIC_CODE(0x00500c10, nfs::file::StreamEntryTransfer::Complete);
NFS_BIND_CODE(0x00500d80, nfs::file::StreamEntryTransfer::Begin);
NFS_DIAGNOSTIC_CODE(0x00500d80, nfs::file::StreamEntryTransfer::Begin);
