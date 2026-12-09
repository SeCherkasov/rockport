#include "game/world/streaming/world_streaming_depth.h"
#include "game/render/resources/render_resource_fixups.h"
#include "game/file/archives/sorted_record_table.h"
#include "game/file/archives/solid_section_registry.h"
#include "game/file/archives/solid_resource_bindings.h"
#include "game/attrib/images/geometry_chunk_loader.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/runtime_memory.h"
#include "game/render/models/scene_model.h"
#include "game/render/resources/scene_resource_chunks.h"
#include "game/runtime/exit_registry.h"
#include "game/file/archives/object_package.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstdint>
#include <cstring>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// Native entry 0x005070E0: cdecl (chunk, context), bare ret, object in EAX.
// Validation precedes writes; record callbacks and publication retain native order.

namespace nfs::file {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

constinit ObjectPackageListNode retainedPackageRing{};
constinit ObjectPackageListNode rejectedPackageRing{};

ObjectPackageListNode* RetainedPackages() {
    return &retainedPackageRing;
}

ObjectPackageListNode* RejectedPackages() {
    return &rejectedPackageRing;
}

void AppendPackage(ObjectPackageListNode* head, ObjectPackageListNode* link) {
    ObjectPackageListNode* const tail = head->previous;
    tail->next = link;
    head->previous = link;
    link->previous = tail;
    link->next = head;
}

ObjectPackageListNode* NFS_THISCALL DrainPackageObjects(ObjectPackageListNode* head) {
    for (ObjectPackageListNode* link = head->next; link != head; link = head->next) {
        ObjectPackageListNode* const next = link->next;
        ObjectPackageListNode* const previous = link->previous;
        auto* const object = reinterpret_cast<void*>(
            reinterpret_cast<std::uintptr_t>(link) - ObjectPackageListNode::kObjectOffset);
        previous->next = next;
        next->previous = previous;
        if (object != nullptr) {
            render::SceneModel::DrainSolidReferences(object);
            memory::runtime::Release(object);
        }
    }
    return head;
}

void ReleaseRetainedPackages() { DrainPackageObjects(RetainedPackages()); }
void ReleaseRejectedPackages() { DrainPackageObjects(RejectedPackages()); }

void InitializePackageRing(ObjectPackageListNode* head) {
    head->next = head;
    head->previous = head;
}

int InitializeRetainedPackages() {
    InitializePackageRing(RetainedPackages());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseRetainedPackages);
}

int InitializeRejectedPackages() {
    InitializePackageRing(RejectedPackages());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseRejectedPackages);
}

// 0x00460BF0 bStringHash -- cdecl, one argument, bare `ret`.
// 0x006E3EE0 -- thiscall, one stack argument, `ret 0x4`.
// 0x005051D0 -- thiscall, no stack arguments, bare `ret`.

inline unsigned ReadObjectChunkWord(const unsigned char* source) {
    unsigned value;
    std::memcpy(&value, source, sizeof(value));
    return value;
}

// Validate the declared resource before list initialization or child dispatch.
// The caller must still supply a readable header and its declared allocation.
bool ValidateObjectChunks(const void* chunk) {
    if (chunk == nullptr) {
        return false;
    }
    const auto* cursor = static_cast<const unsigned char*>(chunk);
    if (ReadObjectChunkWord(cursor) != 0x80134010u) {
        return false;
    }
    unsigned remaining = ReadObjectChunkWord(cursor + 4);
    const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(cursor);
    if (address > UINTPTR_MAX - 8u ||
        remaining > UINTPTR_MAX - address - 8u) {
        return false;
    }
    cursor += 8;
    const unsigned char* object = nullptr;
    unsigned names = 0;
    unsigned references = 0;
    unsigned block_size = 0;
    bool has_block = false;
    bool has_names = false;
    bool has_references = false;

    while (remaining != 0) {
        if (remaining < 8u) {
            return false;
        }
        const unsigned tag = ReadObjectChunkWord(cursor);
        const unsigned length = ReadObjectChunkWord(cursor + 4);
        if (length > remaining - 8u) {
            return false;
        }
        const unsigned char* const payload = cursor + 8;
        if (tag == static_cast<unsigned>(ObjectPackageRecord::Object) || tag == static_cast<unsigned>(ObjectPackageRecord::AlignedBlock)) {
            const unsigned padding = static_cast<unsigned>(
                (0u - reinterpret_cast<std::uintptr_t>(payload)) & 0xfu);
            if (padding > length) {
                return false;
            }
            if (tag == static_cast<unsigned>(ObjectPackageRecord::Object)) {
                // Last direct pointer store is object+0x90 (50720E).
                if (length - padding < 0x94u) {
                    return false;
                }
                object = payload + padding;
                const int name_count = static_cast<signed char>(object[0x19]);
                const int reference_count = static_cast<signed char>(object[0x1a]);
                names = name_count > 0 ? static_cast<unsigned>(name_count) : 0u;
                references = reference_count > 0
                                 ? static_cast<unsigned>(reference_count) : 0u;
                has_block = has_names = has_references = false;
            } else if (object == nullptr) {
                return false;
            }
        } else if (tag == static_cast<unsigned>(ObjectPackageRecord::Names) || tag == static_cast<unsigned>(ObjectPackageRecord::References) ||
                   tag == static_cast<unsigned>(ObjectPackageRecord::Block) || tag == static_cast<unsigned>(ObjectPackageRecord::BlockWords) ||
                   tag == static_cast<unsigned>(ObjectPackageRecord::BlockTriples) || tag == static_cast<unsigned>(ObjectPackageRecord::ExtendedBlock) ||
                   tag == static_cast<unsigned>(ObjectPackageRecord::Geometry)) {
            if (object == nullptr) {
                return false;
            }
            if (tag == static_cast<unsigned>(ObjectPackageRecord::Names)) {
                // Remake5051D0 reads/writes eight bytes per signed-byte entry.
                if (names > length / 8u) {
                    return false;
                }
                has_names = true;
            } else if (tag == static_cast<unsigned>(ObjectPackageRecord::References)) {
                if (references > length / 8u) {
                    return false;
                }
                has_references = true;
            } else if (tag == static_cast<unsigned>(ObjectPackageRecord::Block)) {
                block_size = length;
                has_block = true;
            } else if (tag == static_cast<unsigned>(ObjectPackageRecord::BlockWords) || tag == static_cast<unsigned>(ObjectPackageRecord::BlockTriples)) {
                // 5071BC writes block+8 and 5071F5 writes block+0xA.
                const unsigned required = tag == static_cast<unsigned>(ObjectPackageRecord::BlockWords) ? 0xau : 0xcu;
                if (!has_block || block_size < required) {
                    return false;
                }
            }
        }
        cursor += length + 8u;
        remaining -= length + 8u;
    }
    return object != nullptr && (names == 0u || has_names) &&
           (references == 0u || has_references);
}

}  // namespace

ObjectPackage::Statistics& ObjectPackage::MutableStatistics() {
    static constinit Statistics statistics{};
    return statistics;
}

void ObjectPackage::ResetStatistics() {
    auto& stats = MutableStatistics();
    stats.objectCount = 0u;
    stats.objectPayloadBytes = 0u;
    stats.blockPayloadBytes = 0u;
    stats.extendedBlockPayloadBytes = 0u;
}

const ObjectPackageListNode* ObjectPackage::RetainedListHead() {
    return RetainedPackages();
}

void* ObjectPackage::Parse(void* chunk, void* context) {
    if (context == nullptr || !ValidateObjectChunks(chunk)) {
        return nullptr;
    }

    auto* const package = static_cast<ObjectPackageChunk*>(chunk);
    unsigned char* cursor = package->Payload();
    unsigned char* const end = cursor + package->payload_bytes;
    unsigned char* object = nullptr;
    int accepted = 1;

    while (cursor < end) {
        object = AttachRecord(object, cursor, accepted);
        cursor += reinterpret_cast<ObjectPackageChunk*>(cursor)->payload_bytes +
                  sizeof(ObjectPackageChunk);
    }

    if (object != nullptr) {
        reinterpret_cast<ObjectPackageObjectPrefix*>(object)->loaded = 1;
    }
    reinterpret_cast<ObjectPackageContextPrefix*>(context)->completed = 0xffff;
    SolidResourceBindings::ResolveTextures(object);
    ResolveReferences(object);
    Publish(object, context, chunk, accepted);
    return object;
}

unsigned char* ObjectPackage::AttachRecord(unsigned char* object, unsigned char* cursor, int& accepted) {
    const auto* const record = reinterpret_cast<ObjectPackageChunk*>(cursor);
    const unsigned identifier = record->id;
    if (identifier == static_cast<unsigned>(ObjectPackageRecord::Object)) {
        object = reinterpret_cast<unsigned char*>(
            reinterpret_cast<unsigned>(cursor + 0x17) & 0xfffffff0u);
        auto& layout = *reinterpret_cast<ObjectPackageObjectPrefix*>(object);
        layout.object_list_next = object + 0x88;
        layout.object_list_previous = object + 0x88;
    } else if (identifier == static_cast<unsigned>(ObjectPackageRecord::Names)) {
        auto& layout = *reinterpret_cast<ObjectPackageObjectPrefix*>(object);
        const unsigned char seen = layout.loaded;
        layout.names = record->Payload();
        if (seen == 0) {
            for (int i = 0; i < layout.name_count; ++i) {
                ::nfs::str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_00899E28)));
            }
        }
    } else if (identifier == static_cast<unsigned>(ObjectPackageRecord::References)) {
        reinterpret_cast<ObjectPackageObjectPrefix*>(object)->references =
            const_cast<unsigned char*>(record->Payload());
    } else if (identifier == static_cast<unsigned>(ObjectPackageRecord::Block)) {
        reinterpret_cast<ObjectPackageObjectPrefix*>(object)->block =
            const_cast<unsigned char*>(record->Payload());
        auto& stats = MutableStatistics();
        stats.blockPayloadBytes = stats.blockPayloadBytes + At<unsigned>(cursor, 0x04);
    } else if (identifier == static_cast<unsigned>(ObjectPackageRecord::BlockWords)) {
        auto& layout = *reinterpret_cast<ObjectPackageObjectPrefix*>(object);
        reinterpret_cast<ObjectPackageBlockPrefix*>(layout.block)->words =
            const_cast<unsigned char*>(record->Payload());
        // The native reloads object+0x84 after this potentially aliasing store.
        const unsigned word_bytes = At<unsigned>(cursor, 0x04);
        auto* const count_block =
            reinterpret_cast<ObjectPackageBlockPrefix*>(layout.block);
        count_block->word_count = static_cast<std::uint16_t>(word_bytes >> 3);
        auto& stats = MutableStatistics();
        stats.blockPayloadBytes = stats.blockPayloadBytes + At<unsigned>(cursor, 0x04);
    } else if (identifier == static_cast<unsigned>(ObjectPackageRecord::BlockTriples)) {
        auto& layout = *reinterpret_cast<ObjectPackageObjectPrefix*>(object);
        reinterpret_cast<ObjectPackageBlockPrefix*>(layout.block)->triples =
            const_cast<unsigned char*>(record->Payload());
        // Native reloads object+0x84 before reading this record's byte count.
        auto* const count_block =
            reinterpret_cast<ObjectPackageBlockPrefix*>(layout.block);
        const unsigned triple_bytes = record->payload_bytes;
        count_block->triple_count = static_cast<std::uint16_t>(triple_bytes / 12u);
        auto& stats = MutableStatistics();
        stats.blockPayloadBytes = stats.blockPayloadBytes + At<unsigned>(cursor, 0x04);
    } else if (identifier == static_cast<unsigned>(ObjectPackageRecord::ExtendedBlock)) {
        reinterpret_cast<ObjectPackageObjectPrefix*>(object)->extended_data = record->Payload();
        auto& stats = MutableStatistics();
        stats.extendedBlockPayloadBytes =
            stats.extendedBlockPayloadBytes + At<unsigned>(cursor, 0x04);
    } else if (identifier == static_cast<unsigned>(ObjectPackageRecord::AlignedBlock)) {
        const unsigned aligned =
            reinterpret_cast<unsigned>(cursor + 0x17) & 0xfffffff0u;
        reinterpret_cast<ObjectPackageObjectPrefix*>(object)->aligned_block = aligned;
        const unsigned left = At<unsigned>(cursor, 0x04) - aligned +
                              reinterpret_cast<unsigned>(cursor) + sizeof(ObjectPackageChunk);
        reinterpret_cast<ObjectPackageObjectPrefix*>(object)->aligned_block_count =
            static_cast<unsigned char>(left / 80u);
    } else if (identifier == static_cast<unsigned>(ObjectPackageRecord::Geometry)) {
        if (::nfs::attrib::GeometryChunkLoader::Load(
                reinterpret_cast<::nfs::attrib::GeometryTarget*>(object),
                reinterpret_cast<::nfs::attrib::GeometryChunk*>(cursor)) == 0) {
            accepted = 0;
        }
    }
    return object;
}

void ObjectPackage::ResolveReferences(unsigned char* object) {
    // 0x0050728E -- resolve every entry of the reference table against the
    // list at 0x0091C170. Each entry is eight bytes: a key and the answer.
    auto& layout = *reinterpret_cast<ObjectPackageObjectPrefix*>(object);
    auto* entry = reinterpret_cast<ObjectPackageReferenceEntry*>(layout.references);
    int left = layout.reference_count;
    if (left <= 0) return;
    const unsigned anchor =
        reinterpret_cast<unsigned>(render::SceneResourceChunks::MaterialAnchor());
    for (; left > 0; --left) {
        unsigned link = Global<unsigned>(anchor);
        void* found;
        for (;;) {
            if (link == anchor) {
                found = NFS_OBJ(data_008F23E8);
                break;
            }
            const unsigned node = link != 0u ? link - 4u : 0u;
            if (Global<unsigned>(node + 0x0cu) == entry->key) {
                found = reinterpret_cast<void*>(node);
                break;
            }
            link = Global<unsigned>(node + 4u);
        }
        entry->resolved = found;
        ++entry;
    }

}

void ObjectPackage::Publish(unsigned char* object, void* context, void* chunk, int accepted) {
    // 0x005072D1 -- while nothing has taken the global at 0x00925860, an
    // object that is not already marked looks for its partner and the two of
    // them are flagged as a pair.
    auto& layout = *reinterpret_cast<ObjectPackageObjectPrefix*>(object);
    if (Global<int>(NFS_AT(bss_00925860)) == 0 &&
        (layout.flags & 0x10) == 0) {
        void* const other =
            SolidSectionRegistry::Find(layout.key, nullptr);
        if (other != nullptr) {
            layout.flags |= 0x100;
            reinterpret_cast<ObjectPackageObjectPrefix*>(other)->flags |= 0x100;
            if (::nfs::world::WorldStreamingDepth() == 0) {
                layout.flags |= 0x200;
                reinterpret_cast<ObjectPackageObjectPrefix*>(other)->flags |= 0x200;
            }
        }
    }

    auto& binding = *reinterpret_cast<ObjectPackageContextPrefix*>(context);
    void* const bind_owner = binding.bind_owner;
    void* const bind_slots = binding.bind_slots;
    const unsigned key = layout.key;
    void* const bound = ::nfs::file::SortedRecordTable::FindFirst(
        key, bind_slots,
        static_cast<int>(reinterpret_cast<unsigned>(bind_owner)), 0, 8);
    LinkObject(object, bound, accepted);

    auto& stats = MutableStatistics();
    stats.objectCount = stats.objectCount + 1u;
    const auto total = stats.objectPayloadBytes;
    ::nfs::render::RenderResourceFixups::ObjectPackagesDirty() = 1;
    stats.objectPayloadBytes = total + At<unsigned>(chunk, 0x04);
}

void ObjectPackage::LinkObject(unsigned char* object, void* bound, int keep) {
    auto& layout = *reinterpret_cast<ObjectPackageObjectPrefix*>(object);
    auto* const link = reinterpret_cast<ObjectPackageListNode*>(object + ObjectPackageListNode::kObjectOffset);
    if (keep != 0) {
        if (bound != nullptr) {
            reinterpret_cast<ObjectPackageBindingSlot*>(bound)->object = object;
        }
        AppendPackage(RetainedPackages(), link);

        SolidSectionRegistry::AddObjectPresence(layout.key);
    } else {
        if (bound != nullptr) {
            reinterpret_cast<ObjectPackageBindingSlot*>(bound)->object = nullptr;
        }
        AppendPackage(RejectedPackages(), link);
    }

}

}  // namespace nfs::file

NFS_BIND_CODE(0x005070e0, nfs::file::ObjectPackage::Parse);
NFS_DIAGNOSTIC_CODE(0x005070e0, nfs::file::ObjectPackage::Parse);

NFS_BIND_CODE(0x00509660, nfs::file::DrainPackageObjects);
NFS_DIAGNOSTIC_CODE(0x00509660, nfs::file::DrainPackageObjects);
NFS_BIND_CODE(0x00886020, nfs::file::InitializeRejectedPackages);
NFS_DIAGNOSTIC_CODE(0x00886020, nfs::file::InitializeRejectedPackages);
NFS_BIND_CODE(0x00886040, nfs::file::InitializeRetainedPackages);
NFS_DIAGNOSTIC_CODE(0x00886040, nfs::file::InitializeRetainedPackages);
