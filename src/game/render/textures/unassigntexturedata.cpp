#include "game/file/archives/archive_resource_storage.h"
#include "game/file/archives/loaded_texture_header_ring.h"
#include "game/render/resources/render_resource_fixups.h"
#include "game/file/archives/chunk_registration.h"
#include "platform/debug_break.h"
#include "game/car/render/car_skin_composite_cache.h"
#include "game/file/archives/section_texture_bindings.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/textures/texturepack.h"
#include "game/render/textures/profile_textures.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void NFS_THISCALL TextureInfoPlatInterface_Close(void* self);
}  // namespace nfs::render
namespace nfs::sweep22 {
void FEngFontNotifyTextureLoading(void* owner, unsigned char latch);
}  // namespace nfs::sweep22



namespace nfs::render {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

class TextureLookupCache final {
public:
    static void* Find(unsigned key);
    static unsigned Clear(unsigned key);
    static unsigned Register(void* record);
    static void RememberUsed(void* record);

private:
    static TextureLookupCache& Current();

    static unsigned Slot(unsigned key) { return key & 0xffu; }
    static unsigned Key(void* record) { return At<const volatile unsigned>(record, 0x24u); }

    void Publish(unsigned slot, void* record) {
        records_[slot] = record;
        // The pointer store precedes a fresh key read in both native callers.
        keys_[slot] = Key(record);
    }

    void* volatile records_[256];
    volatile unsigned keys_[256];
};

TextureLookupCache& TextureLookupCache::Current() {
    static_assert(offsetof(TextureLookupCache, keys_) == 0x400);
    static_assert(sizeof(TextureLookupCache) == 0x800);
    static constinit TextureLookupCache cache{};
    return cache;
}

void* TextureLookupCache::Find(unsigned key) {
    void* const record = Current().records_[Slot(key)];
    return record != nullptr && Key(record) == key ? record : nullptr;
}

// These two native entries return their selected slot in EAX.
unsigned TextureLookupCache::Clear(unsigned key) {
    const unsigned slot = Slot(key);
    Current().records_[slot] = nullptr;
    return slot;
}

unsigned TextureLookupCache::Register(void* record) {
    const unsigned slot = Slot(Key(record));
    Current().Publish(slot, record);
    return slot;
}

void TextureLookupCache::RememberUsed(void* record) {
    const unsigned slot = Slot(Key(record));
    At<volatile unsigned char>(record, 0x53u) = 1u;
    Current().Publish(slot, record);
}

// 0x004FCEA0 (TexturePack::UnAssignTextureData in the reference map).
// Thiscall (self, first, count), `ret 0x8`. Each texture of the pack whose
// data or palette index falls in [first, first + count) loses that part; a
// texture left with no data is closed and taken out of the table at
// 0x00915198. When exactly one texture was closed, the solids are told which;
// otherwise they are told nothing in particular.
using CloseTextureFn = void NFS_THISCALL(void* self);
using FontNotifyFn = void(void* pack, unsigned char latch);

void NFS_THISCALL UnAssignTextureData_4fcea0(void* self, int first,
                                             int count) {
    auto* const texturePack = static_cast<::nfs::render::TexturePack*>(self);
    int closed = 0;
    void* last = nullptr;
    for (int index = 0; index < texturePack->field_18; ++index) {
        void* const table = At<void*>(texturePack->field_14, 0x74u);
        void* const texture =
            At<void*>(table, static_cast<unsigned>(index) * 8u + 4u);
        if (texture == nullptr) {
            continue;
        }
        bool hit = false;
        if (At<unsigned>(texture, 0x38u) != 0u) {
            const int at = At<int>(texture, 0x30u);
            if (at >= first && at < first + count) {
                hit = true;
                At<unsigned>(texture, 0x70u) = 0u;
            }
        }
        if (At<unsigned>(texture, 0x3cu) != 0u) {
            const int at = At<int>(texture, 0x34u);
            if (at >= first && at < first + count) {
                hit = true;
                At<unsigned>(texture, 0x74u) = 0u;
            }
        }
        if (At<unsigned>(texture, 0x70u) != 0u || !hit) {
            continue;
        }

        // 0x004FCF25.
        ::nfs::Named<CloseTextureFn>(&::nfs::render::TextureInfoPlatInterface_Close)(texture);
        TextureLookupCache::Clear(At<const volatile unsigned>(texture, 0x24u));
        const unsigned key = At<const volatile unsigned>(texture, 0x24u);
        if (key == 0x530b82b0u || key == 0x530b82b1u || key == 0x530b82b2u ||
            key == 0x530b82b3u) {
            ::nfs::car::CarSkinCompositeCache::Invalidate(key);
        }
        ++closed;
        last = texture;
    }

    // 0x004FCF84.
    ::nfs::file::SectionTextureBindings::NotifyOwner(
        self, closed == 1 ? last : nullptr, 0u);
    ::nfs::Named<FontNotifyFn>(&::nfs::sweep22::FEngFontNotifyTextureLoading)(self, 0u);
    ::nfs::render::RenderResourceFixups::TextureBindingsDirty() = 1u;
}

// 0x00503400 (GetTextureInfo in the reference map). Cdecl (key, warn,
// unloaded), answering the texture record or null.
//
// The last record found for each low byte of the key is cached at
// 0x00915198. Failing that, the packs on the ring at 0x009173F8 are asked in
// turn -- but only when the key's byte in the filter at 0x0091A0DC is set --
// either through their hash table (unloaded textures too) or for a loaded
// texture. A pack that answers moves to the front of the ring, and the record
// is marked used and cached with its key at 0x00915598. The PC render-target
// probe at 0x006CB320 always returns null; the first match in the alias
// table at 0x00915FA8 decides. A miss with `warn` set answers the fallback
// texture at 0x00916040 (0x0050351A), or breaks at 0x0045CD20 if none exists.
// Without `warn`, a miss returns null.
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded) {
    // Persistent bindings stay baseline across live graphics-profile changes.
    // Profile replacements are resolved only into transient draw arguments.
    if (key != 0u) {
        if (void* const cached = TextureLookupCache::Find(key);
            cached != nullptr && !IsProfileTextureRecord(cached)) return cached;

        unsigned char* const ring = ::nfs::OpaqueAt(NFS_ADDR(::nfs::file::LoadedTextureHeaderRing()));
        const bool listed =
            file::KeyPresenceTable::ReadGlobalBucket(key) != 0u;
        for (void* pack = *reinterpret_cast<void**>(ring);
             listed && pack != ring; pack = At<void*>(pack, 0x0u)) {
            if (IsProfileTexturePack(pack)) continue;
            void* const texture = unloaded != 0
                ? ::nfs::file::TextureRecordRegistry::FindInPack(pack, key)
                : ::nfs::file::TextureRecordRegistry::FindReady(pack, key);
            if (texture == nullptr) {
                continue;
            }

            // 0x005034C2: to the front of the ring.
            void* const next = At<void*>(pack, 0x0u);
            void* const previous = At<void*>(pack, 0x4u);
            At<void*>(previous, 0x0u) = next;
            At<void*>(next, 0x4u) = previous;
            void* const front = *reinterpret_cast<void**>(ring);
            *reinterpret_cast<void**>(ring) = pack;
            At<void*>(front, 0x4u) = pack;
            At<void*>(pack, 0x0u) = front;
            At<void*>(pack, 0x4u) = ring;

            TextureLookupCache::RememberUsed(texture);
            return texture;
        }

        const unsigned count = NFS_OBJ(bss_00915FA8);
        for (unsigned index = 0u; index < count; ++index) {
            if (Global<unsigned>(NFS_AT(bss_009159A0) + index * 4u) == key) {
                void* const alias =
                    Global<void*>(NFS_AT(bss_00915A30) + index * 4u);
                if (alias != nullptr && !IsProfileTextureRecord(alias)) {
                    return alias;
                }
                break;
            }
        }
    }

    // 0x00503512.
    if (warn != 0) {
        void* const fallback = Global<void*>(NFS_ADDR(::nfs::file::DefaultTextureEntrySlot()));
        if (fallback != nullptr) {
            return fallback;
        }
        ::nfs::platform::BreakIntoDebugger();
    }
    return nullptr;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fcd40, nfs::render::TextureLookupCache::Register);
NFS_DIAGNOSTIC_CODE(0x004fcd40, nfs::render::TextureLookupCache::Register);
NFS_BIND_CODE(0x004fcd60, nfs::render::TextureLookupCache::Clear);
NFS_DIAGNOSTIC_CODE(0x004fcd60, nfs::render::TextureLookupCache::Clear);
NFS_BIND_CODE(0x004fcd80, nfs::render::TextureLookupCache::Find);
NFS_DIAGNOSTIC_CODE(0x004fcd80, nfs::render::TextureLookupCache::Find);
NFS_BIND_CODE(0x004fcea0, nfs::render::UnAssignTextureData_4fcea0);
NFS_DIAGNOSTIC_CODE(0x004fcea0, nfs::render::UnAssignTextureData_4fcea0);
NFS_BIND_CODE(0x00503400, nfs::render::GetTextureInfo_503400);
NFS_DIAGNOSTIC_CODE(0x00503400, nfs::render::GetTextureInfo_503400);
