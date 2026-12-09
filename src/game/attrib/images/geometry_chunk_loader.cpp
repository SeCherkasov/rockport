#include "game/render/resources/geometry_record_ring.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/render/shaders/shader_registry.h"
#include "game/containers/ordered_tree_construction.h"
#include "game/memory/pools/fast_memory.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "game/attrib/images/geometry_chunk_loader.h"

#include "core/fill.h"
#include "core/field.h"
#include "game/attrib/instances/attrib.h"
#include "game/render/shaders/shader_catalog.h"
#include "game/attrib/images/material_tree.h"
#include "platform/render.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstdint>
#include <cstring>

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::stl {
void** NFS_THISCALL EraseRange_6e3340(void* tree, void** result, void* first, void* last);
}

namespace nfs::attrib {
namespace {

template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(reinterpret_cast<unsigned>(base) + offset);
}

template<class T> volatile T& Global(unsigned address) {
    return Field<T>(reinterpret_cast<void*>(address));
}

MaterialTree* MaterialCache() {
    return reinterpret_cast<MaterialTree*>(NFS_AT(bss_009877C0));
}

void ReleaseMaterialCache() {
    auto* const tree = MaterialCache();
    auto& head = Field<MaterialNode*>(tree, offsetof(MaterialTree, head));
    auto* const previousHead = head;
    void* discarded;
    stl::EraseRange_6e3340(tree, &discarded, Field<MaterialNode*>(previousHead),
                           previousHead);
    if (auto* const releasedHead = head; releasedHead != nullptr) {
        memory::FastMem::Global().Free(releasedHead, sizeof(MaterialNode), "STL");
    }
    head = nullptr;
    Field<unsigned>(tree, offsetof(MaterialTree, size)) = 0;
}

__attribute__((force_align_arg_pointer))
int InitializeMaterialCache() {
    auto* const storage = reinterpret_cast<containers::OrderedTreeStorage*>(MaterialCache());
    storage->ConstructEmpty({&containers::AllocateSentinel_6dd6f0,
                             offsetof(MaterialNode, is_nil)});
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseMaterialCache);
}

unsigned Addr(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned char* Bytes(void* pointer, unsigned offset) {
    return reinterpret_cast<unsigned char*>(Addr(pointer) + offset);
}
GeometryElement* Element(GeometryNode* node, unsigned offset) {
    return reinterpret_cast<GeometryElement*>(Bytes(node->elements, offset));
}
unsigned char* AlignUp(void* chunk, unsigned mask) {
    return reinterpret_cast<unsigned char*>((Addr(chunk) + 8u + mask) & ~mask);
}

unsigned ReadChunkWord(const unsigned char* source) {
    unsigned value;
    std::memcpy(&value, source, sizeof(value));
    return value;
}

// Preserve the accepted malformed-input policy before any publication.
bool ValidateChunks(const void* block) {
    if (block == nullptr) {
        return false;
    }
    const auto* cursor = static_cast<const unsigned char*>(block);
    unsigned remaining = ReadChunkWord(cursor + 4);
    const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(cursor);
    if (address > UINTPTR_MAX - 8u ||
        remaining > UINTPTR_MAX - address - 8u) {
        return false;
    }
    cursor += 8;
    const unsigned char* header = nullptr;
    const unsigned char* elements = nullptr;
    unsigned element_count = 0;
    unsigned vertex_index = 0;
    unsigned name_index = 0;

    while (remaining != 0) {
        if (remaining < 8u) {
            return false;
        }
        const unsigned tag = ReadChunkWord(cursor);
        const unsigned length = ReadChunkWord(cursor + 4);
        if (length > remaining - 8u) {
            return false;
        }
        const unsigned char* const payload = cursor + 8;
        if (tag == 0x00134900u || tag == 0x00134b02u ||
            tag == 0x00134b03u || tag == 0x00134b01u) {
            const unsigned mask = tag == 0x00134b01u ? 0x7fu : 0xfu;
            const unsigned padding = static_cast<unsigned>(
                (0u - reinterpret_cast<std::uintptr_t>(payload)) & mask);
            if (padding > length) {
                return false;
            }
            const unsigned char* const aligned = payload + padding;
            const unsigned available = length - padding;
            if (tag == 0x00134900u) {
                // Header reads extend through count +0x2C (6E3FBD).
                if (available < 0x30u) {
                    return false;
                }
                header = aligned;
                element_count = ReadChunkWord(header + 0x10);
                if (element_count > 0x7fffffffu) {
                    return false;
                }
                elements = nullptr;
            } else {
                if (header == nullptr) {
                    return false;
                }
                if (tag == 0x00134b02u) {
                    if (element_count > available / 0x68u) {
                        return false;
                    }
                    elements = aligned;
                    for (unsigned i = 0; i < element_count; ++i) {
                        // Factory 6D635E..6D6369 publishes indices 0..30.
                        // The following physical word is opaque, not a shader.
                        if (ReadChunkWord(elements + i * 0x68u + 0x30u) >=
                            ::nfs::render::ShaderRegistry::SlotCount) {
                            return false;
                        }
                    }
                } else if (tag == 0x00134b03u) {
                    if (ReadChunkWord(header + 0x2c) > available / 2u) {
                        return false;
                    }
                } else if (available != 0) {
                    if (elements == nullptr || vertex_index >= element_count) {
                        return false;
                    }
                    // Mirror CarryRun without writes: both branches advance
                    // across consecutive elements with the same shader index.
                    ++vertex_index;
                    while (vertex_index < element_count &&
                           ReadChunkWord(elements + vertex_index * 0x68u + 0x30u) ==
                               ReadChunkWord(elements + (vertex_index - 1u) *
                                                           0x68u + 0x30u)) {
                        ++vertex_index;
                    }
                }
            }
        } else if (tag == 0x00134c02u) {
            if (header == nullptr || elements == nullptr ||
                name_index >= element_count ||
                std::memchr(payload, '\0', length) == nullptr) {
                return false;
            }
            ++name_index;
        }
        cursor += length + 8u;
        remaining -= length + 8u;
    }
    return true;
}

}  // namespace

struct GeometryChunkLoader::LoadState {
    GeometryTarget* target;
    unsigned char* cursor;
    const unsigned char* end;
    GeometryNode* node;
    unsigned nameOffset;
    int vertexIndex;
    int answer;
    CollectionHandle bound;
    MaterialValue value;
    volatile int state;
    int cleanupState;

    void PublishHeader();
    void LinkElements();
    bool LoadIndices();
    bool LoadVertices();
    void CarryRun(GeometryElement* built, bool carryBuffer);
    void ResolveMaterial();
};

void GeometryChunkLoader::LoadState::PublishHeader() {
    node = reinterpret_cast<GeometryNode*>(AlignUp(cursor, 0xfu));
    node->field_20 = 0;
    target->geometry = node;
    auto* const sentinel = reinterpret_cast<GeometryNode*>(::nfs::render::GeometryRecordRingAddress());
    GeometryNode* const tail = Global<GeometryNode*>(::nfs::render::GeometryRecordTailAddress());
    tail->next = node;
    Global<GeometryNode*>(::nfs::render::GeometryRecordTailAddress()) = node;
    node->previous = tail;
    node->next = sentinel;
}

void GeometryChunkLoader::LoadState::LinkElements() {
    node = target->geometry;
    node->elements = reinterpret_cast<GeometryElement*>(AlignUp(cursor, 0xfu));
    if (node->element_count <= 0) return;
    unsigned taken = 0;
    unsigned offset = 0;
    do {
        GeometryElement* const element = Element(node, offset);
        element->shader = ::nfs::render::ShaderRegistry::ReadVolatile(element->shader_index);
        ++taken;
        offset += 0x68u;
    } while (static_cast<int>(taken) < node->element_count);
}

bool GeometryChunkLoader::LoadState::LoadIndices() {
    node = target->geometry;
    const unsigned count = node->index_count;
    unsigned char* const source = AlignUp(cursor, 0xfu);
    node->index_data = Addr(source);
    if (count == 0) {
        node->index_buffer = nullptr;
        node->index_data = 0;
        return true;
    }
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    const long created = platform::render::CreateBuffer(device, count * 2u, false, reinterpret_cast<void**>(Bytes(node, 0x28)));
    if (created < 0) {
        node->index_buffer = nullptr;
        return false;
    }
    void* buffer = node->index_buffer;
    if (buffer == nullptr) return false;
    void* locked = nullptr;
    const long lockResult = platform::render::MapBuffer(buffer, 0, 0, &locked, ::nfs::platform::render::MapAccess::Write);
    if (lockResult < 0 || locked == nullptr) {
        node->index_buffer = nullptr;
        platform::render::ReleaseObject(buffer);
        return false;
    }
    // Lock can update the node; the native copy takes its count afterwards.
    CopyBlock(locked, source, node->index_count * 2u);
    buffer = node->index_buffer;
    platform::render::UnlockBuffer(buffer);
    return true;
}

void GeometryChunkLoader::LoadState::CarryRun(GeometryElement* built, bool carryBuffer) {
    vertexIndex = static_cast<int>(static_cast<unsigned>(vertexIndex) + 1u);
    while (vertexIndex < node->element_count) {
        GeometryElement* const element = Element(node, static_cast<unsigned>(vertexIndex) * 0x68u);
        if (element->shader_index != Field<unsigned>(Bytes(element, 0xffffffc8u))) return;
        element->vertex_data = 0;
        element->vertex_bytes = 0;
        element->vertex_buffer = carryBuffer ? built->vertex_buffer : nullptr;
        element->vertex_count = built->vertex_count;
        vertexIndex = static_cast<int>(static_cast<unsigned>(vertexIndex) + 1u);
    }
}

bool GeometryChunkLoader::LoadState::LoadVertices() {
    node = target->geometry;
    unsigned char* const source = AlignUp(cursor, 0x7fu);
    const unsigned length = Addr(cursor) + 8u + Field<unsigned>(cursor, 4) - Addr(source);
    if (length == 0) return true;
    GeometryElement* const element = Element(node, static_cast<unsigned>(vertexIndex) * 0x68u);
    element->vertex_data = Addr(source);
    element->vertex_bytes = length;
    if (Global<unsigned char>(NFS_AT(bss_00982A90)) != 0 && node->field_0c >= 0) {
        if (node->field_20 == 0) node->field_20 = 1;
        CarryRun(element, false);
        return true;
    }
    void* shader = element->shader;
    if (shader == nullptr || Field<unsigned>(shader, 8) == 0) return false;
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    const long created = platform::render::CreateBuffer(device, length, false, reinterpret_cast<void**>(Bytes(element, 0x54)));
    if (created < 0) {
        element->vertex_buffer = nullptr;
        return false;
    }
    shader = element->shader;
    if (shader == nullptr) return false;
    const unsigned stride = Field<unsigned>(shader, 8);
    if (stride == 0) return false;
    element->vertex_count = element->vertex_bytes / stride;
    void* buffer = element->vertex_buffer;
    if (buffer == nullptr) return false;
    void* locked = nullptr;
    const long lockResult = platform::render::MapBuffer(buffer, 0, 0, &locked, ::nfs::platform::render::MapAccess::Write);
    if (lockResult < 0 || locked == nullptr) {
        element->vertex_buffer = nullptr;
        platform::render::ReleaseObject(buffer);
        return false;
    }
    const unsigned bytes = element->vertex_bytes;
    const unsigned data = element->vertex_data;
    CopyBlock(locked, reinterpret_cast<const void*>(data), bytes);
    buffer = element->vertex_buffer;
    platform::render::UnlockBuffer(buffer);
    CarryRun(element, true);
    return true;
}

void GeometryChunkLoader::LoadState::ResolveMaterial() {
    GeometryElement* const element = Element(node, nameOffset);
    nameOffset += 0x68u;
    char* const name = reinterpret_cast<char*>(Bytes(cursor, 8));
    element->name = name;
    unsigned key = Named<unsigned(const char*)>(&HashString)(name);
    MaterialNode* found = nullptr;
    auto* const tree = MaterialCache();
    tree->Find<MaterialValue>(&found, &key);
    if (found == Field<MaterialNode*>(tree, offsetof(MaterialTree, head))) {
        CollectionHandle* const actual = CollectionHandle::BindMaterial(&bound, key, 0, nullptr);
        state = 0;
        value.key = key;
        CollectionHandle::CopyMaterial(&value.handle, actual);
        state = 1;
        MaterialInsertResult inserted;
        MaterialInsertResult* const answer =
            MaterialTreeEntries::InsertUnique(tree, &inserted, &value);
        // Follow the returned result cell, including a callback-selected cell.
        found = Field<MaterialNode*>(answer);
        state = 0;
        HandleRelease(&value.handle);
        state = -1;
        HandleRelease(&bound);
    }
    CollectionHandle* const carried = &found->value.handle;
    element->material = carried;
    if (Field<void*>(carried, 4) != nullptr) {
        const unsigned base = Field<unsigned>(carried, 8);
        render::ShaderCatalog::Find(*reinterpret_cast<const render::ShaderNameHash*>(base + 0x30u));
    }
}

int NFS_THISCALL GeometryChunkLoader::Load(GeometryTarget* target, GeometryChunk* block) {
    if (target == nullptr || !ValidateChunks(block)) return 0;
    LoadState load;
    load.target = target;
    load.cursor = Bytes(block, 8);
    load.end = Bytes(load.cursor, block->payload_bytes);
    load.node = nullptr;
    load.nameOffset = 0;
    load.vertexIndex = 0;
    load.answer = 0;
    load.state = -1;
    platform::RunWithRuntimeCleanup(&Run, &Cleanup, &load);
    return load.answer;
}

void GeometryChunkLoader::Run(void* payload) {
    auto& load = *static_cast<LoadState*>(payload);
    while (Addr(load.cursor) < Addr(load.end)) {
        switch (Field<unsigned>(load.cursor)) {
        case 0x00134900u: load.PublishHeader(); break;
        case 0x00134b02u: load.LinkElements(); break;
        case 0x00134b03u: if (!load.LoadIndices()) return; break;
        case 0x00134b01u: if (!load.LoadVertices()) return; break;
        case 0x00134c02u: load.ResolveMaterial(); break;
        default: break;
        }
        load.cursor = Bytes(load.cursor, Field<unsigned>(load.cursor, 4) + 8u);
    }
    load.answer = 1;
}

void GeometryChunkLoader::Cleanup(void* payload) {
    auto& load = *static_cast<LoadState*>(payload);
    const int state = load.state;
    if (state < 0) return;
    load.state = state - 1;
    load.cleanupState = state;
    platform::RunWithRuntimeCleanup(&CleanupOne, &Cleanup, &load);
}

void GeometryChunkLoader::CleanupOne(void* payload) {
    auto& load = *static_cast<LoadState*>(payload);
    if (load.cleanupState == 1) {
        // 0x006BE420 adjusts the map value by four bytes before release.
        load.value.handle.Release();
    } else {
        // 87E6C0 passes the bound handle itself.
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&load.bound));
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00888b70, nfs::attrib::InitializeMaterialCache);
NFS_DIAGNOSTIC_CODE(0x00888b70, nfs::attrib::InitializeMaterialCache);
