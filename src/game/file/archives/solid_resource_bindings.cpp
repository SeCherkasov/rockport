#include "game/file/archives/solid_resource_bindings.h"
#include "game/file/archives/streamed_texture_bindings.h"

#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::render {
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
void* Find_502820(unsigned key);
}
namespace nfs::file {
namespace {

struct __attribute__((may_alias)) ResourceBinding {
    unsigned key;
    void* value;
};
struct __attribute__((may_alias)) SolidBindings {
    unsigned char unk_00[0x19];
    signed char texture_count;
    signed char secondary_count;
    unsigned char unk_1b[0x11];
    ResourceBinding* textures;
    unsigned char unk_30[0xc];
    ResourceBinding* secondary;
};
struct __attribute__((may_alias)) SolidReference {
    unsigned char unk_00[0xc];
    SolidBindings* solid;
};
static_assert(sizeof(ResourceBinding) == 8);
static_assert(offsetof(ResourceBinding, value) == 4);
static_assert(offsetof(SolidBindings, texture_count) == 0x19);
static_assert(offsetof(SolidBindings, secondary_count) == 0x1a);
static_assert(offsetof(SolidBindings, textures) == 0x2c);
static_assert(offsetof(SolidBindings, secondary) == 0x3c);
static_assert(offsetof(SolidReference, solid) == 0xc);

bool RebindingSuspended() {
    unsigned suspended;
    __builtin_memcpy(&suspended, reinterpret_cast<void*>(NFS_AT(bss_00925860)), 4);
    return suspended != 0;
}

// Keep the binding's address across the callback, but reload the containing
// table and signed count for the next iteration. They belong to the package,
// and its callbacks can change them while a handle is being refreshed.
template <bool Loading>
unsigned char RefreshTextureTable(SolidBindings& solid, void* owner) {
    unsigned char changed = 0;
    for (int index = 0; index < solid.texture_count; ++index) {
        ResourceBinding* const binding = solid.textures + index;
        void* const before = binding->value;
        const unsigned key = binding->key;
        void* const after = Loading
            ? StreamedTextureBindings::ResolveDefault(before, key, owner)
            : StreamedTextureBindings::ReplaceStale(before, key, owner);
        // The callback can change this very slot. Compare against its current
        // value, matching native [esi+4], rather than the saved input handle.
        if (after != binding->value) {
            binding->value = after;
            changed = 1;
        }
    }
    return changed;
}
}  // namespace

int NFS_THISCALL SolidResourceBindings::ReplaceTextureKey(
    void* self, unsigned oldKey, unsigned newKey) {
    SolidBindings* const solid = static_cast<SolidReference*>(self)->solid;
    if (solid == nullptr) return 0;
    ResourceBinding* const table = solid->textures;
    const int count = solid->texture_count;
    for (int index = 0; index < count; ++index) {
        ResourceBinding& binding = table[index];
        if (binding.key != oldKey) continue;
        binding.key = newKey;
        binding.value = ::nfs::render::GetTextureInfo_503400(newKey, 1, 0);
        return 1;
    }
    return 0;
}

void* NFS_THISCALL SolidResourceBindings::RepointSecondaryKey(
    void* self, unsigned oldKey, unsigned newKey) {
    void* const found = ::nfs::render::Find_502820(newKey);
    if (found == nullptr) return found;
    auto& solid = *static_cast<SolidBindings*>(self);
    const int count = solid.secondary_count;
    ResourceBinding* binding = solid.secondary;
    for (int remaining = count; remaining > 0; --remaining, ++binding) {
        if (binding->key == oldKey) binding->value = found;
    }
    return found;
}

void NFS_THISCALL SolidResourceBindings::ResolveTextures(void* self) {
    if (RebindingSuspended()) return;
    auto& solid = *static_cast<SolidBindings*>(self);
    for (int index = 0; index < solid.texture_count; ++index) {
        ResourceBinding* const binding = solid.textures + index;
        const unsigned key = binding->key;
        binding->value = ::nfs::render::GetTextureInfo_503400(key, 1, 0);
    }
}

void NFS_THISCALL SolidResourceBindings::ResolveSecondary(void* self) {
    auto& solid = *static_cast<SolidBindings*>(self);
    // This native loop snapshots its count and cursor, unlike the texture
    // loop above. Secondary lookup callbacks do not change that traversal.
    const int count = solid.secondary_count;
    ResourceBinding* binding = solid.secondary;
    for (int remaining = count; remaining > 0; --remaining, ++binding)
        binding->value = ::nfs::render::Find_502820(binding->key);
}

unsigned char NFS_THISCALL SolidResourceBindings::TexturesLoaded(void* self, void* owner) {
    return RefreshTextureTable<true>(*static_cast<SolidBindings*>(self), owner);
}
unsigned char NFS_THISCALL SolidResourceBindings::TexturesUnloaded(void* self, void* owner) {
    return RefreshTextureTable<false>(*static_cast<SolidBindings*>(self), owner);
}
}  // namespace nfs::file
