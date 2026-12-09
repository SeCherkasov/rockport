#include "game/file/archives/solid_list_chunk_bindings.h"

#include "game/file/archives/chunk_registration.h"
#include "game/file/archives/object_package.h"
#include "game/file/archives/solid_section_registry.h"
#include "game/file/legacy/streampack.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::file {

struct __attribute__((may_alias)) SolidStreamingLoadArguments {
    SolidListChunk* volatile chunk;
    unsigned unk_04;
    SolidStreamingPack* volatile pack;
};
struct __attribute__((may_alias)) SolidStreamingReleaseArguments {
    void* volatile reply;
    const unsigned* volatile entry;
    SolidStreamingPack* volatile pack;
};
static_assert(sizeof(SolidStreamingLoadArguments) == 12);
static_assert(sizeof(SolidStreamingReleaseArguments) == 12);
static_assert(offsetof(SolidStreamingLoadArguments, pack) == 8);
static_assert(offsetof(SolidStreamingReleaseArguments, reply) == 0);
static_assert(offsetof(SolidStreamingReleaseArguments, entry) == 4);
static_assert(offsetof(SolidStreamingReleaseArguments, pack) == 8);

namespace {
enum class SolidChunkKind : unsigned {
    List = 0x80134000u,
    Header = 0x80134001u,
    Body = 0x80134010u,
};
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
SolidListChunk* ChunkAt(unsigned address) {
    return reinterpret_cast<SolidListChunk*>(address);
}

struct ListSection {
    void* current = nullptr;

    void LoadChild(SolidListChunk* child) {
        const auto kind = static_cast<SolidChunkKind>(child->tag);
        if (kind == SolidChunkKind::Header) {
            NotifyLoaded();
            current = StreamChunkRegistration::Decode(child);
        } else if (kind == SolidChunkKind::Body) {
            ObjectPackage::Parse(child, current);
        }
    }
    void UnloadChild(SolidListChunk* child) {
        const auto kind = static_cast<SolidChunkKind>(child->tag);
        if (kind == SolidChunkKind::Header) {
            current = SolidListChunkBindings::UnloadHeader(child);
        } else if (kind == SolidChunkKind::Body) {
            ObjectPackage::Release(child, current);
        }
    }
    void NotifyLoaded() const {
        if (current != nullptr) SolidSectionRegistry::RebindPendingReferences(current);
    }
};

template<bool loading> int WalkList(SolidListChunk* chunk) {
    if (static_cast<SolidChunkKind>(chunk->tag) != SolidChunkKind::List) return 0;
    const unsigned size = chunk->payloadBytes;
    unsigned address = Address(chunk) + 8u;
    const unsigned end = address + size;
    ListSection section;
    while (address < end) {
        auto* const child = ChunkAt(address);
        if constexpr (loading) section.LoadChild(child);
        else section.UnloadChild(child);
        // The selected loader can publish into this same size word.
        const unsigned childBytes = child->payloadBytes;
        address += childBytes + 8u;
    }
    if constexpr (loading) section.NotifyLoaded();
    return 1;
}

void PrepareStreamingBody(SolidListChunk* chunk) {
    if (static_cast<SolidChunkKind>(chunk->tag) == SolidChunkKind::Body) return;
    // Both PC endian hooks are bare RET. The non-body path still reads +4.
    (void)chunk->payloadBytes;
}
volatile SolidStreamingPack& PackFields(SolidStreamingPack* pack) {
    return *Opaque(pack);
}
}  // namespace

int SolidListChunkBindings::LoadList(SolidListChunk* chunk) { return WalkList<true>(chunk); }
int SolidListChunkBindings::UnloadList(SolidListChunk* chunk) { return WalkList<false>(chunk); }

void SolidListChunkBindings::UnloadPackHeader(StreamPackPrefix*) {
    asm volatile(
        "mov 4(%%esp),%%eax\n\t"
        "mov %c[buffer](%%eax),%%ecx\n\t"
        "mov %%ecx,4(%%esp)\n\t"
        "jmp %P[unload]"
        :: [buffer] "i"(offsetof(StreamPackPrefix, buffer)),
           [unload] "i"(&SolidListChunkBindings::UnloadHeader) : "memory");
}

void SolidListChunkBindings::LoadStreamingEntry(SolidListChunk*, void*, SolidStreamingPack*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&SolidListChunkBindings::LoadEntry));
}
void SolidListChunkBindings::ReleaseStreamingEntry(void*, const unsigned*, SolidStreamingPack*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&SolidListChunkBindings::ReleaseEntry));
}
void SolidListChunkBindings::LoadEntry(SolidStreamingLoadArguments* arguments) {
    LoadBorrowed(*arguments);
}
void SolidListChunkBindings::ReleaseEntry(SolidStreamingReleaseArguments* arguments) {
    ReleaseBorrowed(*arguments);
}
void SolidListChunkBindings::LoadBorrowed(SolidStreamingLoadArguments& arguments) {
    auto* const chunk = arguments.chunk;
    PrepareStreamingBody(chunk);
    // Native 5076A8 first reads the physical third word after swap/walk.
    auto* const pack = arguments.pack;
    void* const section = PackFields(pack).section;
    ObjectPackage::Parse(chunk, section);
    SolidSectionRegistry::RebindPendingReferences(PackFields(pack).section);
}
void SolidListChunkBindings::ReleaseBorrowed(SolidStreamingReleaseArguments& arguments) {
    const unsigned* const entry = arguments.entry;
    const unsigned key = *reinterpret_cast<const volatile unsigned*>(entry);
    if (SolidSectionRegistry::Find(key, nullptr) == nullptr) return;
    auto* const pack = arguments.pack;
    void* const section = PackFields(pack).section;
    void* const reply = arguments.reply;
    ObjectPackage::Release(reply, section);
}

}  // namespace nfs::file

NFS_BIND_CODE(0x005075a0, nfs::file::SolidListChunkBindings::LoadList);
NFS_DIAGNOSTIC_CODE(0x005075a0, nfs::file::SolidListChunkBindings::LoadList);
NFS_BIND_CODE(0x00507680, nfs::file::SolidListChunkBindings::LoadStreamingEntry);
NFS_DIAGNOSTIC_CODE(0x00507680, nfs::file::SolidListChunkBindings::LoadStreamingEntry);
NFS_BIND_CODE(0x005076d0, nfs::file::SolidListChunkBindings::ReleaseStreamingEntry);
NFS_DIAGNOSTIC_CODE(0x005076d0, nfs::file::SolidListChunkBindings::ReleaseStreamingEntry);
NFS_BIND_CODE(0x00507740, nfs::file::SolidListChunkBindings::UnloadPackHeader);
NFS_DIAGNOSTIC_CODE(0x00507740, nfs::file::SolidListChunkBindings::UnloadPackHeader);
