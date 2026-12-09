#include "game/file/archives/chunk_registration.h"
#include "game/file/archives/chunk_registration_records.h"
#include "game/file/archives/solid_section_registry.h"
#include "game/file/archives/stream_pack_header_loading.h"
#include "game/file/archives/texture_pack_chunk_loader.h"

#include "core/opaque.h"
#include "core/hook.h"
#include "game/file/original_data/objects.h"
#include "game/render/resources/render_resource_lists.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape24 {
bool WalkBlocks_6be460(const void* base);
}
namespace nfs::file {
using namespace registration;
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

constinit KeyPresenceTable::Storage KeyPresenceTable::global_{};

void* KeyPresenceTable::Global() {
    return &GlobalStorage();
}
unsigned NFS_THISCALL KeyPresenceTable::CountForKey(void* self, unsigned key) {
    return static_cast<Storage*>(self)->buckets[BucketIndex(key)];
}
unsigned char* NFS_THISCALL KeyPresenceTable::Add(void* self, unsigned key) {
    auto& table = *static_cast<Storage*>(self);
    ++table.count;
    auto& bucket = table.buckets[BucketIndex(key)];
    ++bucket;
    return &bucket;
}
unsigned char* NFS_THISCALL KeyPresenceTable::Drop(void* self, unsigned key) {
    auto& table = *static_cast<Storage*>(self);
    --table.count;
    auto& bucket = table.buckets[BucketIndex(key)];
    --bucket;
    return &bucket;
}

void* StreamChunkRegistration::FindHeldValue(void* owner, void* value) {
    Link* const head = &static_cast<Chunk*>(owner)->held_values;
    for (Link* link = head->next; link != head; link = link->next) {
        auto* const node = reinterpret_cast<HeldNode*>(link);
        // The holder's first word is borrowed, too.
        void* first;
        __builtin_memcpy(&first, node->held, sizeof first);
        if (first == value) return node;
    }
    return nullptr;
}
void* StreamChunkRegistration::FindHeldRecord(void* owner, void* value) {
    Link* const head = &static_cast<Chunk*>(owner)->held_records;
    for (Link* link = head->next; link != head; link = link->next) {
        auto* const node = reinterpret_cast<HeldNode*>(link);
        if (node->held == value) return node;
    }
    return nullptr;
}

void* StreamChunkRegistration::Decode(void* block) {
    auto* const outer = static_cast<Block*>(block);
    auto* cursor = reinterpret_cast<Block*>(outer->Payload());
    unsigned char* const end = outer->Payload() + outer->bytes;
    Chunk* chunk = nullptr;
    while (reinterpret_cast<unsigned>(cursor) < reinterpret_cast<unsigned>(end)) {
        switch (cursor->tag) {
        case 0x00134002u:
            chunk = reinterpret_cast<Chunk*>(cursor->Payload());
            PushBack(reinterpret_cast<Link*>(SolidSectionRegistry::LoadedSectionHead()),
                     &chunk->links);
            ++NFS_OBJ(bss_00915180);
            break;
        case 0x00134003u: chunk->records = cursor->Payload(); break;
        case 0x00134004u: chunk->bindings = cursor->Payload(); break;
        case 0x80134008u: ::nfs::shape24::WalkBlocks_6be460(cursor); break;
        }
        cursor = cursor->Next();
    }
    if (chunk != nullptr) chunk->loaded = 1;
    // Retail writes the two sentinel pairs even if no opening tag was seen.
    // Form addresses as integer offsets to retain that native malformed-input
    // behavior instead of making null member access an optimizer assumption.
    const unsigned base = reinterpret_cast<unsigned>(chunk);
    Link* const records = reinterpret_cast<Link*>(base + 0x80u);
    records->next = records;
    records->previous = records;
    Link* const values = reinterpret_cast<Link*>(base + 0x88u);
    values->next = values;
    values->previous = values;
    return chunk;
}

void* StreamChunkRegistration::AdoptRead(StreamPackHeaderTables* request) {
    auto& read = *static_cast<volatile StreamPackHeaderTables*>(request);
    // 64A980/64A990 are bare RET on PC. Keep the original query and size
    // loads even though their only use was choosing those no-op calls.
    (void)read.headerReady;
    void* const buffer = read.buffer;
    (void)reinterpret_cast<volatile Block*>(buffer)->bytes;
    auto* const decoded = static_cast<Chunk*>(Decode(buffer));
    const volatile Chunk* const chunk = decoded;
    read.records = chunk->bindings;
    read.recordCountWord = reinterpret_cast<unsigned>(chunk->content);
    read.word_18 = reinterpret_cast<unsigned>(decoded);
    if (chunk->secondary_records != nullptr) {
        read.resourceOffset = reinterpret_cast<unsigned>(chunk->secondary_data);
        read.resourceSize = reinterpret_cast<unsigned>(chunk->secondary_records);
    }
    return decoded;
}

NFS_BIND_CODE(0x00501870, StreamChunkRegistration::AdoptRead);
NFS_DIAGNOSTIC_CODE(0x00501870, StreamChunkRegistration::AdoptRead);

unsigned StreamChunkRegistration::VisitLoaded() {
    const unsigned head = ::nfs::Opaque(
        reinterpret_cast<unsigned>(SolidSectionRegistry::LoadedSectionHead()));
    unsigned node = *reinterpret_cast<volatile unsigned*>(head);
    while (node != head) node = *reinterpret_cast<volatile unsigned*>(node);
    return node;
}
static_assert(sizeof(render::RenderResourceList<render::RenderResource>) == 8);
static_assert(offsetof(render::RenderResourceList<render::RenderResource>, head) == 0);
constinit render::RenderResourceList<render::RenderResource> StreamingRequestRing::resources_{};

int StreamingRequestRing::Enlist(void* node) {
    if (node == nullptr) return 0;
    auto* const entry = static_cast<render::RenderListNode*>(node);
    auto& head = Resources().head;
    auto* const last = head.previous;
    last->next = entry;
    head.previous = entry;
    entry->previous = last;
    entry->next = &head;
    return 1;
}

int StreamingRequestRing::Delist(void* node) {
    if (node == nullptr) return 0;
    auto* const entry = static_cast<render::RenderListNode*>(node);
    auto* const next = entry->next;
    auto* const previous = entry->previous;
    previous->next = next;
    next->previous = previous;
    return 1;
}

void* VramChunkRegistry::Load(void* block) {
    // +0xc locates the following block; its header is sixteen bytes in.
    struct __attribute__((may_alias)) Container {
        unsigned unk_00[3];
        unsigned following_offset;
    };
    struct __attribute__((may_alias)) Record {
        Link links;
        unsigned unk_08[2];
        unsigned live;
        unsigned char* end;
    };
    static_assert(offsetof(Record, live) == 0x10);
    auto* const base = static_cast<unsigned char*>(block);
    auto* const neighbour = base + static_cast<Container*>(block)->following_offset;
    auto* const header = reinterpret_cast<Block*>(neighbour + 0x10);
    unsigned char* const end = header->Payload() + header->bytes;
    auto* const record = reinterpret_cast<Record*>(base + 0x10);
    if (record->live == 0) record->live = 1;
    record->end = end;
    PushBack(reinterpret_cast<Link*>(&TextureTransferRing::Head()), &record->links);
    return record;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x00500970, nfs::file::KeyPresenceTable::CountForKey);
NFS_DIAGNOSTIC_CODE(0x00500970, nfs::file::KeyPresenceTable::CountForKey);
NFS_BIND_CODE(0x00500990, nfs::file::KeyPresenceTable::Add);
NFS_DIAGNOSTIC_CODE(0x00500990, nfs::file::KeyPresenceTable::Add);
NFS_BIND_CODE(0x005009b0, nfs::file::KeyPresenceTable::Drop);
NFS_DIAGNOSTIC_CODE(0x005009b0, nfs::file::KeyPresenceTable::Drop);
NFS_BIND_CODE(0x005016f0, nfs::file::StreamChunkRegistration::FindHeldValue);
NFS_DIAGNOSTIC_CODE(0x005016f0, nfs::file::StreamChunkRegistration::FindHeldValue);
NFS_BIND_CODE(0x00501730, nfs::file::StreamChunkRegistration::FindHeldRecord);
NFS_DIAGNOSTIC_CODE(0x00501730, nfs::file::StreamChunkRegistration::FindHeldRecord);
NFS_BIND_CODE(0x00501760, nfs::file::StreamChunkRegistration::Decode);
NFS_DIAGNOSTIC_CODE(0x00501760, nfs::file::StreamChunkRegistration::Decode);
NFS_BIND_CODE(0x005018d0, nfs::file::StreamChunkRegistration::VisitLoaded);
NFS_DIAGNOSTIC_CODE(0x005018d0, nfs::file::StreamChunkRegistration::VisitLoaded);
NFS_BIND_CODE(0x00501d00, nfs::file::StreamingRequestRing::Enlist);
NFS_DIAGNOSTIC_CODE(0x00501d00, nfs::file::StreamingRequestRing::Enlist);
NFS_BIND_CODE(0x00501d30, nfs::file::StreamingRequestRing::Delist);
NFS_DIAGNOSTIC_CODE(0x00501d30, nfs::file::StreamingRequestRing::Delist);
NFS_BIND_CODE(0x00502c40, nfs::file::VramChunkRegistry::Load);
NFS_DIAGNOSTIC_CODE(0x00502c40, nfs::file::VramChunkRegistry::Load);
