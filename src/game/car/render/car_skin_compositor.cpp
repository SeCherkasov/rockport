#include "core/original_data/shared/text_tokens.h"
#include "game/car/original_data/car_variant_suffixes.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/car/render/car_skin_compositor.h"
#include "game/runtime/original_data/objects.h"
#include "game/car/render/car_skin_composite_cache.h"
#include "core/field.h"
#include "core/fill.h"
#include "game/render/textures/texture_images.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep41 {
int DumpPreComp(void* source, void* texture);
using DumpPreCompFn = int(void* source, void* texture);
}  // namespace nfs::sweep41

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int NFS_THISCALL HasAttribute_747a50(void* part, unsigned key);
}  // namespace nfs::frontend
namespace nfs::render {
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
}  // namespace nfs::render
namespace nfs::str {
unsigned Hash(const char* text);
unsigned HashSeeded(const char* text, unsigned seed);
}  // namespace nfs::str
namespace nfs::sweep19 {
void CompositeRim(void* record);
}  // namespace nfs::sweep19



namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned InitializeGlossMapNameHash() {
    const unsigned key = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008B00D4)));
    Global<unsigned>(NFS_AT(bss_009883A0)) = key;
    return key;
}

using TextureFn = void*(unsigned hash, int, int);
using HashFn = unsigned(const char* text);
using SeededFn = unsigned(const char* text, unsigned seed);
using AttributeFn = void* NFS_THISCALL(void* part, unsigned key,
                                       int index);
using LayerHashFn = unsigned(void* part, unsigned name, int kind);
using LockFn = void* NFS_THISCALL(void* texture, int level);
using HasFn = int NFS_THISCALL(void* part, unsigned key);
using ParamFn = unsigned NFS_THISCALL(void* part, unsigned key,
                                      unsigned fallback);
using CarFn = void(void* car);
using DumpFn = int (unsigned* layer, void* skin);

// Borrows the public operation's scratch until its final unlock.
int PrepareLayer(void* car, void* skin, bool wide, unsigned* layer, unsigned& count) {
    HashFn* const hash = ::nfs::Named<HashFn>(&::nfs::str::Hash);
    AttributeFn* const attribute = ::nfs::CodeAt<AttributeFn>(0x00739730u);
    ParamFn* const param = ::nfs::CodeAt<ParamFn>(0x00747ac0u);
    TextureFn* const texture_of = ::nfs::Named<TextureFn>(&::nfs::render::GetTextureInfo_503400);
    LockFn* const lock_palette = ::nfs::CodeAt<LockFn>(0x006bedc0u);
    const auto text = [](unsigned address) {
        return reinterpret_cast<const char*>(address);
    };

    void* const part = At<void*>(car, 0x17c);
    if (part != nullptr) {
        layer[0] = ::nfs::CodeAt<LayerHashFn>(0x007493a0u)(
            part, At<unsigned>(car, 0x0), At<signed char>(car, 0x7));
        void* const value = attribute(part, hash(text(NFS_AT(rdata_008B4C4C))), 0);
        layer[7] = value != nullptr ? At<unsigned>(value, 0x4) : 0u;
        if (layer[7] == 0u) {
            return 0;
        }
    }
    do {
        const unsigned name = layer[0];
        if (name == 0u) {
            break;
        }
        void* const picture = texture_of(name, 0, 0);
        layer[1] = reinterpret_cast<unsigned>(picture);
        if (picture == nullptr) {
            layer[0] = 0u;
            break;
        }
        void* const image = ::nfs::render::TextureImages::Lock(
            *static_cast<::nfs::render::TextureImageTarget*>(picture));
        layer[3] = reinterpret_cast<unsigned>(image);
        if (!wide) {
            layer[4] = reinterpret_cast<unsigned>(lock_palette(picture, 0));
        }
        if (image == nullptr) {
            layer[0] = 0u;
            break;
        }
        if (NFS_OBJ(alternateVinylResourceMode) != 0u ||
            At<unsigned char>(car, 0x7) == 2u) {
            ::nfs::Named<::nfs::sweep41::DumpPreCompFn>(&::nfs::sweep41::DumpPreComp)(layer, skin);
            return 1;
        }
        void* const mask = texture_of(
            ::nfs::Named<SeededFn>(&::nfs::str::HashSeeded)(text(NFS_AT(carVinylMaskSuffix)), name), 0, 0);
        layer[2] = reinterpret_cast<unsigned>(mask);
        if (mask == nullptr) {
            layer[0] = 0u;
            break;
        }
        void* const shape = ::nfs::render::TextureImages::Lock(
            *static_cast<::nfs::render::TextureImageTarget*>(mask));
        layer[5] = reinterpret_cast<unsigned>(shape);
        if (!wide) {
            layer[6] = reinterpret_cast<unsigned>(lock_palette(mask, 0));
        }
        if (shape == nullptr) {
            layer[0] = 0u;
            break;
        }
        void* const owner = At<void*>(car, 0x17c);
        if (owner != nullptr &&
            ::nfs::Named<HasFn>(&::nfs::frontend::HasAttribute_747a50)(owner, hash(text(NFS_AT(remapFieldToken)))) != 0) {
            layer[8] = param(owner, hash(text(NFS_AT(remapFieldToken))), 0u);
            if (layer[8] != 0u) {
                for (unsigned k = 0; k < 4u; ++k) {
                    const unsigned shift = k * 8u;
                    void* const piece = At<void*>(car, 0x184u + k * 4u);
                    unsigned colour;
                    if (piece != nullptr) {
                        const unsigned red =
                            param(piece, hash(text(NFS_AT(rdata_008A15D0))), 0u);
                        const unsigned green =
                            param(piece, hash(text(NFS_AT(rdata_008A15C8))), 0u);
                        const unsigned blue =
                            param(piece, hash(text(NFS_AT(rdata_008A15C0))), 0u);
                        const unsigned alpha =
                            param(piece, hash(text(NFS_AT(rdata_008B4C58))), 0u);
                        colour = ((((alpha << 8) | blue) << 8 | green) << 8) |
                                 red;
                    } else {
                        colour = 0xffu << shift;
                    }
                    layer[9 + k] = colour;
                }
            }
        }
        ++count;
    } while (false);

    return -1;
}

int ComposeAndCache(void* car, void* skin, unsigned packed,
                    unsigned* layer, unsigned count, unsigned* params) {
    ::nfs::Named<CarFn>(&::nfs::sweep19::CompositeRim)(car);
    params[0] = reinterpret_cast<unsigned>(skin);
    for (unsigned i = 1; i <= 5u; ++i) {
        params[i] = packed;
    }
    ::nfs::CopyWords(params + 6, layer, 13u);
    params[19] = count;
    int result = 1;
    if (::nfs::car::CarSkinCompositeCache::Contains(
            reinterpret_cast<const ::nfs::car::SkinCompositeRecord*>(params)) == 0) {
        ::nfs::car::CarSkinCompositeCache::Store(
            reinterpret_cast<const ::nfs::car::SkinCompositeRecord*>(params));
        result = At<unsigned char>(skin, 0x4a) == 8u
                     ? CarSkinCompositor::ComposeIndexed(reinterpret_cast<SkinCompositeRecord*>(params))
                     : CarSkinCompositor::ComposeTrueColour(reinterpret_cast<SkinCompositeRecord*>(params));
    }
    return result;
}

void ReleaseLayerLocks(unsigned* layer) {
    void* const picture = reinterpret_cast<void*>(layer[1]);
    void* const mask = reinterpret_cast<void*>(layer[2]);
    if (layer[3] != 0u) {
        ::nfs::render::TextureImages::Unlock(
            *static_cast<::nfs::render::TextureImageTarget*>(picture));
    }
    if (layer[5] != 0u) {
        ::nfs::render::TextureImages::Unlock(
            *static_cast<::nfs::render::TextureImageTarget*>(mask));
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00749520, 1243 bytes. cdecl on the car record, bare `ret`.
//
// Puts the car skin back together. The skin texture is the one hashed at
// +0x3C; a skin of format 0x20 is wide and locks no palettes. The base paint
// part at +0x178 gives four channels (0x008A15D0, 0x008A15C8, 0x008A15C0 and
// 0x008B4C58, low to high). The single vinyl layer comes from the part at
// +0x17C: its hash (0x007493A0), its texture and the mask texture named
// after it with the seed 0x008B4C2C, both locked, and when the part carries
// 0x008B46EC, four colours packed the same way from the parts at +0x184 on,
// 0xFF shifted into place for a missing one. A layer that has no value
// under 0x008B4C4C ends the call with zero. With the dump switch at
// 0x009B09FC set, or +0x7 equal to 2, the layer is dumped (0x0073B360)
// instead and the answer is one.
//
// Otherwise the rim is composited (0x007535E0), and the parameters -- the
// skin, the base colour five times, the layer and the count of layers --
// are matched against the cache (0x0073AC30); on a miss the cache is
// refreshed and the skin composited, by 0x00748AD0 for format 8 and by
// 0x0073B010 otherwise. The locks are released last and the answer is the
// compositor's, or one on a hit. The loop over layers runs once, so it is
// written straight.
int CarSkinCompositor::Compose(void* car) {
    HashFn* const hash = ::nfs::Named<HashFn>(&::nfs::str::Hash);
    AttributeFn* const attribute = ::nfs::CodeAt<AttributeFn>(0x00739730u);
    TextureFn* const texture_of = ::nfs::Named<TextureFn>(&::nfs::render::GetTextureInfo_503400);
    const auto text = [](unsigned address) {
        return reinterpret_cast<const char*>(address);
    };

    const unsigned skin_hash = At<unsigned>(car, 0x3c);
    if (skin_hash == 0u) {
        return 1;
    }
    void* const skin = texture_of(skin_hash, 0, 0);
    if (skin == nullptr) {
        return 1;
    }
    const bool wide = At<unsigned char>(skin, 0x4a) == 0x20u;
    void* const base = At<void*>(car, 0x178);
    if (base == nullptr) {
        return 1;
    }
    unsigned channel[4];
    const unsigned kChannels[4] = {NFS_AT(rdata_008A15D0), NFS_AT(rdata_008A15C8), NFS_AT(rdata_008A15C0),
                                   NFS_AT(rdata_008B4C58)};
    for (unsigned i = 0; i < 4u; ++i) {
        void* const value =
            attribute(base, hash(text(kChannels[i])), 0);
        channel[i] = value != nullptr ? At<unsigned>(value, 0x4) : 0u;
    }
    const unsigned packed = ((((channel[3] << 8) | channel[2]) << 8 |
                              channel[1]) << 8) | channel[0];

    unsigned layer[13];
    ::nfs::FillWords(layer, 0u, 13u);
    unsigned count = 0;
    unsigned params[20];
    const int terminal = PrepareLayer(car, skin, wide, layer, count);
    if (terminal >= 0) {
        return terminal;
    }
    const int result = ComposeAndCache(car, skin, packed, layer, count, params);
    ReleaseLayerLocks(layer);
    return result;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00749520, nfs::car::CarSkinCompositor::Compose);
NFS_DIAGNOSTIC_CODE(0x00749520, nfs::car::CarSkinCompositor::Compose);

NFS_BIND_CODE(0x00888df0, nfs::car::InitializeGlossMapNameHash);
NFS_DIAGNOSTIC_CODE(0x00888df0, nfs::car::InitializeGlossMapNameHash);
