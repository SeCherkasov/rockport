#include "game/render/geometry/render_pools.h"
#include "game/file/archives/loaded_texture_header_ring.h"
#include "game/memory/pools/objpool.h"
#include "game/render/textures/texturepack.h"
#include "game/string/shared_string_pool.h"
#include "game/file/archives/texture_pack_header_bindings.h"
#include "game/file/archives/stream_pack_header_loading.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned Hash(const char* text); }
namespace nfs::render {
void NFS_THISCALL UnAssignTextureData_4fcea0(void* self, int first, int count);
}  // namespace nfs::render

namespace nfs::file {

struct __attribute__((may_alias)) TextureHeaderLoadArguments {
    void* volatile chunkOrStream;
};
struct __attribute__((may_alias)) TextureHeaderUnloadArguments {
    void* volatile chunkOrEnd;
};
static_assert(sizeof(TextureHeaderLoadArguments) == 4);
static_assert(sizeof(TextureHeaderUnloadArguments) == 4);
static_assert(offsetof(TextureHeaderLoadArguments, chunkOrStream) == 0);
static_assert(offsetof(TextureHeaderUnloadArguments, chunkOrEnd) == 0);

namespace {

enum class HeaderChunkKind : unsigned {
    Header = 0x33310001u,
    Metadata = 0x33310002u,
    Auxiliary = 0x33310003u,
    Records = 0x33310004u,
    Names = 0x33310005u,
};

struct HeaderTables {
    TexturePackHeader* header = nullptr;
    void* records = nullptr;
    void* names = nullptr;
    unsigned metadataCount = 0;
    unsigned recordCount = 0;
    unsigned nameCount = 0;
};

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
unsigned ImageAddress(const void* pointer) {
    return reinterpret_cast<unsigned>(pointer);
}
volatile TexturePackHeader& HeaderFields(TexturePackHeader* header) {
    // Missing-header continuations still access null+6C/70/74/78.
    return *Opaque(header);
}
volatile TexturePackHeaderStream& StreamFields(TexturePackHeaderStream* stream) {
    return *Opaque(stream);
}

HeaderTables ScanLoadHeader(TexturePackChunkPrefix& chunk) {
    const unsigned bytes = chunk.payloadBytes;
    unsigned address = ImageAddress(&chunk) + 8u;
    const unsigned end = address + bytes;
    HeaderTables tables;
    while (address != end) {
        auto* const child = reinterpret_cast<TexturePackChunkPrefix*>(address);
        const auto kind = static_cast<HeaderChunkKind>(child->tag);
        void* const payload = reinterpret_cast<void*>(address + 8u);
        switch (kind) {
        case HeaderChunkKind::Header:
            tables.header = static_cast<TexturePackHeader*>(payload);
            break;
        case HeaderChunkKind::Metadata:
            HeaderFields(tables.header).metadata = payload;
            tables.metadataCount = child->payloadBytes >> 3;
            break;
        case HeaderChunkKind::Auxiliary:
            HeaderFields(tables.header).auxiliary = payload;
            break;
        case HeaderChunkKind::Records:
            tables.records = payload;
            tables.recordCount = child->payloadBytes / 0x7cu;
            break;
        case HeaderChunkKind::Names:
            tables.nameCount = child->payloadBytes >> 5;
            tables.names = payload;
            break;
        }
        // Header publications can alias the size of this child.
        const unsigned childBytes = child->payloadBytes;
        address += childBytes + 8u;
    }
    return tables;
}

void AcquireStreamStrings(TexturePackHeaderStream& stream, TexturePackHeader* header) {
    const unsigned nameAddress = ImageAddress(header) + 4u;
    const unsigned fileAddress = ImageAddress(header) + 0x20u;
    const char* const empty = reinterpret_cast<const char*>(NFS_AT(rdata_00899E10));
    const char* const name = nameAddress == 0 ? empty : reinterpret_cast<const char*>(nameAddress);
    const char* const file = fileAddress == 0 ? empty : reinterpret_cast<const char*>(fileAddress);
    stream.name = str::SharedStringPool::Current().Allocate(name);
    const char* const sharedFile = str::SharedStringPool::Current().Allocate(file);
    // 507A08 reads name after the second acquisition, before either store.
    const char* const hashName = stream.name;
    stream.file = sharedFile;
    stream.header = header;
    using HashFn = unsigned(const char*);
    stream.nameHash = Named<HashFn>(&str::Hash)(hashName);
}

TexturePackHeaderStream* LoadedTextureHeaders() {
    return OpaqueAt<TexturePackHeaderStream>(NFS_ADDR(::nfs::file::LoadedTextureHeaderRing()));
}

void NFS_THISCALL DestroyTextureHeaderStream(void* node) {
    auto* const stream = static_cast<TexturePackHeaderStream*>(node);
    TexturePackHeaderStream* const next = stream->next;
    TexturePackHeaderStream* const previous = stream->previous;
    previous->next = next;
    next->previous = previous;
    str::SharedStringPool::ReleaseCurrent(stream->name);
    str::SharedStringPool::ReleaseCurrent(stream->file);
}

void NFS_THISCALL ReleaseTextureHeaderRing(containers::RingLinks* ring) {
    ring->DrainPooled(&DestroyTextureHeaderStream,
        OpaqueAt<memory::ObjPool*>(::nfs::render::kTexturePackPool.Address()));
}

void ReleaseLoadedTextureHeaders() {
    ReleaseTextureHeaderRing(reinterpret_cast<containers::RingLinks*>(LoadedTextureHeaders()));
}

int InitializeLoadedTextureHeaders() {
    TexturePackHeaderStream* const head = LoadedTextureHeaders();
    head->next = head;
    head->previous = head;
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseLoadedTextureHeaders);
}

void AppendStream(TexturePackHeaderStream& stream, unsigned metadataCount) {
    stream.metadataCount = metadataCount;
    stream.word_1c = 0;
    TexturePackHeaderStream* const head = LoadedTextureHeaders();
    TexturePackHeaderStream* const tail = head->previous;
    tail->next = &stream;
    head->previous = &stream;
    stream.previous = tail;
    stream.next = head;
}

struct HeaderLoad {
    TextureHeaderLoadArguments* arguments;
    volatile int stage = -1;
    TexturePackHeader* reply = nullptr;
};

void ReleaseFailedStream(void* payload) {
    auto& load = *static_cast<HeaderLoad*>(payload);
    if (load.stage == 0) {
        load.stage = -1;
        // Funclet 86DE80 reads the reused incoming cell, even if a callback
        // replaced it after allocation. Keep the existing cleanup boundary.
        void* const stream = load.arguments->chunkOrStream;
        auto* const pool = *reinterpret_cast<memory::ObjPool* volatile*>(::nfs::render::kTexturePackPool.Address());
        pool->ReleaseObject(stream);
    }
}

void LoadHeader(void* payload) {
    auto& load = *static_cast<HeaderLoad*>(payload);
    auto* const chunk = static_cast<TexturePackChunkPrefix*>(load.arguments->chunkOrStream);
    const HeaderTables tables = ScanLoadHeader(*chunk);
    bool matchingCounts = tables.recordCount == tables.nameCount;
    // Native 5079A0 holds the comparison across the following publication.
    asm volatile("" : "+r"(matchingCounts) :: "memory");
    HeaderFields(tables.header).word_6c = 1;
    if (!matchingCounts) return;

    auto* const pool = Global<memory::ObjPool*>(::nfs::render::kTexturePackPool.Address());
    auto* const stream = static_cast<TexturePackHeaderStream*>(
        pool->TakeFree());
    load.arguments->chunkOrStream = stream;
    load.stage = 0;
    if (stream != nullptr) {
        AcquireStreamStrings(*stream, tables.header);
        AppendStream(*stream, tables.metadataCount);
    }
    // Native 507A49 disarms before publication and the optional attach call.
    load.stage = -1;
    HeaderFields(tables.header).stream = stream;
    if (tables.records != nullptr) {
        render::TexturePack::BindTable(
            reinterpret_cast<render::TexturePack*>(stream),
            tables.records, tables.names, __builtin_bit_cast(int, tables.recordCount));
    }
    load.reply = tables.header;
}

HeaderTables ScanUnloadHeader(TexturePackChunkPrefix& chunk,
                             TextureHeaderUnloadArguments& arguments) {
    const unsigned bytes = chunk.payloadBytes;
    unsigned address = ImageAddress(&chunk) + 8u;
    unsigned end = address + bytes;
    HeaderTables tables;
    // 507A9F reuses the original chunk argument, before the first child read.
    arguments.chunkOrEnd = reinterpret_cast<void*>(end);
    while (address != end) {
        auto* const child = reinterpret_cast<TexturePackChunkPrefix*>(address);
        const auto kind = static_cast<HeaderChunkKind>(child->tag);
        switch (kind) {
        case HeaderChunkKind::Header:
            tables.header = reinterpret_cast<TexturePackHeader*>(address + 8u);
            break;
        case HeaderChunkKind::Records:
            tables.recordCount = child->payloadBytes / 0x7cu;
            // 507ADD restores ECX from that physical cell after division.
            end = ImageAddress(arguments.chunkOrEnd);
            tables.records = reinterpret_cast<void*>(address + 8u);
            break;
        case HeaderChunkKind::Names:
            tables.names = reinterpret_cast<void*>(address + 8u);
            break;
        default:
            break;
        }
        const unsigned childBytes = child->payloadBytes;
        address += childBytes + 8u;
    }
    return tables;
}

void ResetAndReleaseStream(const HeaderTables& tables) {
    auto* const resetStream = HeaderFields(tables.header).stream;
    const unsigned source = StreamFields(resetStream).word_1c;
    render::UnAssignTextureData_4fcea0(resetStream, 0, __builtin_bit_cast(int, source));
    if (tables.records != nullptr) {
        auto* const stream = HeaderFields(tables.header).stream;
        render::TexturePack::UnbindTable(reinterpret_cast<render::TexturePack*>(stream),
            tables.records, tables.names, tables.recordCount);
    }
    auto* const stream = HeaderFields(tables.header).stream;
    if (stream != nullptr) {
        DestroyTextureHeaderStream(stream);
        auto* const pool = Global<memory::ObjPool*>(::nfs::render::kTexturePackPool.Address());
        pool->ReleaseObject(stream);
    }
    HeaderFields(tables.header).stream = nullptr;
}

}  // namespace

void* TexturePackHeaderBindings::ReadHeaderTables(StreamPackHeaderTables* query) {
    auto& tables = *static_cast<volatile StreamPackHeaderTables*>(query);
    const unsigned ready = tables.headerReady;
    auto* const chunk = static_cast<TexturePackChunkPrefix*>(tables.buffer);
    if (ready == 0) CodeAt<void(void*)>(0x0064a980u)(chunk);
    auto* const begin = reinterpret_cast<unsigned char*>(chunk) + sizeof(*chunk);
    const unsigned end = reinterpret_cast<unsigned>(begin) + chunk->payloadBytes;
    CodeAt<void(void*, void*)>(0x0064a990u)(begin, reinterpret_cast<void*>(end));
    TexturePackHeader* const header = Load(chunk);
    tables.records = header->auxiliary;
    tables.recordCountWord = header->stream->metadataCount;
    tables.textureHeader = header;
    return header;
}

TexturePackHeader* TexturePackHeaderBindings::Load(TexturePackChunkPrefix*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 "call %P0\n\tlea 4(%%esp),%%esp\n\tret"
                 :: "i"(&TexturePackHeaderBindings::LoadEntry));
}

TexturePackHeader* TexturePackHeaderBindings::LoadEntry(TextureHeaderLoadArguments* arguments) {
    return LoadBorrowed(*arguments);
}

TexturePackHeader* TexturePackHeaderBindings::LoadBorrowed(TextureHeaderLoadArguments& arguments) {
    HeaderLoad load{&arguments};
    platform::RunWithRuntimeCleanup(LoadHeader, ReleaseFailedStream, &load);
    return load.reply;
}

void TexturePackHeaderBindings::UnloadPackHeader(StreamPackPrefix*) {
    constexpr auto unload = &TexturePackHeaderBindings::Unload;
    asm volatile(
        "mov 4(%%esp),%%eax\n\t"
        "mov %c[buffer](%%eax),%%ecx\n\t"
        "mov %%ecx,4(%%esp)\n\t"
        "jmp %P[unload]"
        :: [buffer] "i"(offsetof(StreamPackPrefix, buffer)),
           [unload] "i"(unload) : "memory");
}

void TexturePackHeaderBindings::Unload(TexturePackChunkPrefix*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 "call %P0\n\tlea 4(%%esp),%%esp\n\tret"
                 :: "i"(&TexturePackHeaderBindings::UnloadEntry));
}

void TexturePackHeaderBindings::UnloadEntry(TextureHeaderUnloadArguments* arguments) {
    UnloadBorrowed(*arguments);
}

void TexturePackHeaderBindings::UnloadBorrowed(TextureHeaderUnloadArguments& arguments) {
    auto* const chunk = static_cast<TexturePackChunkPrefix*>(arguments.chunkOrEnd);
    const HeaderTables tables = ScanUnloadHeader(*chunk, arguments);
    ResetAndReleaseStream(tables);
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00507df0, nfs::file::TexturePackHeaderBindings::ReadHeaderTables);
NFS_DIAGNOSTIC_CODE(0x00507df0, nfs::file::TexturePackHeaderBindings::ReadHeaderTables);
NFS_BIND_CODE(0x00507e50, nfs::file::TexturePackHeaderBindings::UnloadPackHeader);
NFS_DIAGNOSTIC_CODE(0x00507e50, nfs::file::TexturePackHeaderBindings::UnloadPackHeader);
NFS_BIND_CODE(0x00502d10, nfs::file::DestroyTextureHeaderStream);
NFS_DIAGNOSTIC_CODE(0x00502d10, nfs::file::DestroyTextureHeaderStream);
NFS_BIND_CODE(0x005063c0, nfs::file::ReleaseTextureHeaderRing);
NFS_DIAGNOSTIC_CODE(0x005063c0, nfs::file::ReleaseTextureHeaderRing);
NFS_BIND_CODE(0x00886240, nfs::file::InitializeLoadedTextureHeaders);
NFS_DIAGNOSTIC_CODE(0x00886240, nfs::file::InitializeLoadedTextureHeaders);
