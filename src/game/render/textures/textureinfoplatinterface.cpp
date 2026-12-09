#include "game/memory/runtime_memory.h"
#include "game/render/original_data/split_record_addresses.h"
#include "game/containers/linked_list.h"
#include "game/render/resources/retirement.h"
#include "platform/render.h"
#include "platform/fixed_task_pool.h"
#include "platform/win32/render_fp_environment.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/textures/textureinfoplatinterface.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstdint>
#include <limits>
#include <optional>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL ListLinkTail(void* self, unsigned value);
}  // namespace nfs::stl
namespace nfs::str {
int CompareN(const char* left, const char* right, int count);
}  // namespace nfs::str

// TextureInfoPlatInterface, zSim.obj.

namespace nfs::render {
namespace {

// Texture-pack format words are serialized asset tags. Decode them once at
// upload; native resource and pipeline APIs never receive these values.
bool TextureAssetFormat(unsigned tag, platform::render::gpu::Format& format) {
    using F = platform::render::gpu::Format;
    switch (tag) {
    case 21: case 22: format = F::BGRA8; break;
    case 23: format = F::RGB565; break;
    case 25: format = F::ARGB1555; break;
    case 26: format = F::ARGB4444; break;
    case 28: format = F::A8; break;
    case 50: format = F::L8; break;
    case 112: format = F::RG16F; break;
    case 113: format = F::RGBA16F; break;
    case 114: format = F::R32F; break;
    case 116: format = F::RGBA32F; break;
    case 0x31545844: format = F::BC1; break;
    case 0x33545844: format = F::BC2; break;
    case 0x35545844: format = F::BC3; break;
    default: return false;
    }
    return true;
}

bool TryExpandPalette(const TextureInfoPlatInterface& texture,
                      const unsigned char* source, const unsigned* palette,
                      unsigned* target, unsigned capacity) {
    constexpr unsigned maximumTexels = 2u * 1024u * 1024u;
    constexpr unsigned minimumTexels = 128u * 1024u;
    constexpr unsigned chunkTexels = 16u * 1024u;
    const int levels = texture.field_4e;
    if (texture.field_44 <= 0 || texture.field_46 <= 0 ||
        levels <= 0 || levels > 31 || !capacity || capacity > maximumTexels)
        return false;
    const unsigned width = static_cast<unsigned>(texture.field_44);
    const unsigned height = static_cast<unsigned>(texture.field_46);
    unsigned count = 0;
    for (int level = 0; level < levels; ++level) {
        // Positive signed-short dimensions keep each product below INT_MAX.
        const unsigned mip = (width >> level) * (height >> level);
        if (mip > capacity - count) return false;
        count += mip;
    }
    if (count < minimumTexels) return false;

    const auto span = [](const void* pointer, unsigned bytes) {
        const auto address = reinterpret_cast<std::uintptr_t>(pointer);
        return address && bytes <= std::numeric_limits<std::uintptr_t>::max() - address;
    };
    const auto overlaps = [](const void* first, unsigned firstBytes,
                             const void* second, unsigned secondBytes) {
        const auto a = reinterpret_cast<std::uintptr_t>(first);
        const auto b = reinterpret_cast<std::uintptr_t>(second);
        return a <= b ? b - a < firstBytes : a - b < secondBytes;
    };
    const unsigned outputBytes = capacity * sizeof(unsigned);
    constexpr unsigned paletteBytes = 256u * sizeof(unsigned);
    if (!span(source, count) || !span(palette, paletteBytes) ||
        !span(target, outputBytes) || !span(&texture, sizeof(texture)) ||
        overlaps(target, outputBytes, source, count) ||
        overlaps(target, outputBytes, palette, paletteBytes) ||
        overlaps(target, outputBytes, &texture, sizeof(texture))) return false;

    unsigned short control;
    unsigned mxcsr;
    asm volatile("fnstcw %0; stmxcsr %1" : "=m"(control), "=m"(mxcsr));
    // Check before holding exceptions: unmasked callers retain the old loop.
    if ((control & 0x3fu) != 0x3fu || (mxcsr & 0x1f80u) != 0x1f80u)
        return false;
    struct Expansion {
        const unsigned char* source;
        const unsigned* palette;
        unsigned* target;
        unsigned count;
        bool completed = false;
        std::optional<platform::render::detail::ScopedNativeFpEnvironment> environment{};
    } expansion{source, palette, target, count};
    // Include cold pool construction in the owner's full FP/native cleanup.
    platform::RunWithRuntimeCleanup([](void* value) {
        auto& expansion = *static_cast<Expansion*>(value);
        expansion.environment.emplace();
        platform::ComputeTaskGroup group;
        group.WithGroup([&]() -> bool {
            if (!group) return false;
            if (!group.Submit((expansion.count + chunkTexels - 1u) / chunkTexels,
                [](void* value, unsigned job) {
                    auto& expansion = *static_cast<Expansion*>(value);
                    const unsigned first = job * chunkTexels;
                    const unsigned left = expansion.count - first;
                    const unsigned last = first + (left < chunkTexels ? left : chunkTexels);
                    for (unsigned i = first; i < last; ++i)
                        expansion.target[i] = expansion.palette[expansion.source[i]];
                }, &expansion)) return false;
            expansion.completed = group.Wait();
            return expansion.completed;
        });
    }, [](void* value) {
        static_cast<Expansion*>(value)->environment.reset();
    }, &expansion);
    return expansion.completed;
}


template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x006DDD90, 686 bytes (TextureInfoPlatInterface::Init in the reference
// map). thiscall on the texture record, plain `ret`.
//
// The platform half at [self] drops a texture it already holds (0x006D99C0
// on 0x00987F08, then off its list). A record named like 0x008AFFEC with
// +0x54 set gets 2 there. Without pixels at +0x70 nothing more happens.
//
// Format 0x29 (P8) is expanded through the palette at +0x74 into a buffer
// of 4 * +0x38 bytes, level by level, and becomes 0x15 with four times the
// pitch; +0x4A takes 0x20. With 0x00982AE8 set the slot is cleared and the
// work stops. Unless +0x68 names 0x03E871F1, 0x00982AE0 drops top levels:
// both sides are divided by twice the number dropped. Slot 0x5C of the
// device at 0x00982BDC creates the texture; on success the half joins the
// list at 0x00987EC0 and every kept level is locked, copied at the pitch
// shifted two bits per level, and unlocked. Both early exits keep the
// expanded buffer, as the original does.
void NFS_THISCALL Init_6ddd90(void* self) {
    auto* const texture_info_plat_interface = static_cast<TextureInfoPlatInterface*>(self);
    using DropFn = void* NFS_THISCALL(void* list, unsigned texture);
    using CompareFn = int(const char* left, const char* right, int count);
    auto* const plat = static_cast<unsigned char*>(texture_info_plat_interface->field_00);
    void** const slot = reinterpret_cast<void**>(plat + 0x18);

    if (*slot != nullptr) {
        ::nfs::Named<DropFn>(&::nfs::stl::ListLinkTail)(
            &ResourceRetirement::HeldTextureInterfaces(), At<unsigned>(plat, 0x18));
        void* const next = At<void*>(plat, 0x0);
        void* const prev = At<void*>(plat, 0x4);
        At<void*>(plat, 0x18) = nullptr;
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
    }
    if (::nfs::Named<CompareFn>(&::nfs::str::CompareN)(
            texture_info_plat_interface->field_0c,
            reinterpret_cast<const char*>(NFS_AT(trackBarrierTexturePrefix)), 0x10) == 0 &&
        texture_info_plat_interface->field_54 != 0) {
        texture_info_plat_interface->field_54 = 2;
    }
    const unsigned char* pixels = texture_info_plat_interface->field_70;
    if (pixels == nullptr) {
        return;
    }
    unsigned format = At<unsigned>(plat, 0x14);
    int pitch = texture_info_plat_interface->field_40;
    bool owned = false;
    if (format == 0x29u) {
        const unsigned* const palette = texture_info_plat_interface->field_74;
        const unsigned capacity = texture_info_plat_interface->field_38;
        unsigned* const expanded = static_cast<unsigned*>(
            ::nfs::memory::runtime::Allocate(capacity << 2));
        const unsigned char* source = pixels;
        unsigned* target = expanded;
        pixels = reinterpret_cast<const unsigned char*>(expanded);
        owned = true;
        if (!TryExpandPalette(*texture_info_plat_interface, source, palette, target, capacity)) {
            for (int level = 0; level < texture_info_plat_interface->field_4e; ++level) {
                int count = (texture_info_plat_interface->field_46 >> level) *
                            (texture_info_plat_interface->field_44 >> level);
                for (; count > 0; --count) {
                    *target++ = palette[*source++];
                }
            }
        }
        pitch *= 4;
        format = 0x15u;
        texture_info_plat_interface->field_4a = 0x20;
    }
    if (Global<unsigned char>(NFS_AT(bss_00982AE8)) != 0) {
        *slot = nullptr;
        return;
    }
    int dropped = 0;
    const TextureInfoField68Prefix* const kind = texture_info_plat_interface->field_68;
    const bool keep =
        kind != nullptr && kind->field_10 == 0x03e871f1u;
    if (Global<int>(NFS_AT(bss_00982AE0)) > 0 && !keep) {
        const signed char levels = texture_info_plat_interface->field_4e;
        if (levels > Global<int>(NFS_AT(bss_00982AE0))) {
            dropped = Global<int>(NFS_AT(bss_00982AE0));
        } else if (levels > 1) {
            dropped = levels - 1;
        }
        if (dropped != 0) {
            const int divisor = dropped + dropped;
            texture_info_plat_interface->field_44 =
                static_cast<short>(texture_info_plat_interface->field_44 / divisor);
            texture_info_plat_interface->field_46 =
                static_cast<short>(texture_info_plat_interface->field_46 / divisor);
        }
    }
    void* const device = NFS_OBJ(bss_00982BDC, .field_00);
    platform::render::gpu::Format nativeFormat;
    if (!TextureAssetFormat(format, nativeFormat)) { *slot = nullptr; return; }
    ::nfs::platform::render::CreateImage(device, {{static_cast<unsigned>(texture_info_plat_interface->field_44), static_cast<unsigned>(texture_info_plat_interface->field_46)}, nativeFormat, static_cast<unsigned>(texture_info_plat_interface->field_4e - dropped), 1, 1, false, format == 22}, slot);
    if (*slot == nullptr) {
        return;
    }
    auto* const records = reinterpret_cast<containers::RingLinks*>(
        &ResourceRetirement::TextureRecords());
    void* const tail = records->previous;
    At<void*>(tail, 0x0) = plat;
    records->previous = plat;
    At<void*>(plat, 0x4) = tail;
    At<unsigned>(plat, 0x0) = reinterpret_cast<unsigned>(records);

    const unsigned char* source = pixels;
    int kept = texture_info_plat_interface->field_4e;
    if (dropped > 0) {
        kept -= dropped;
        for (int left = dropped; left != 0; --left) {
            source += pitch;
            pitch /= 4;
        }
    }
    for (int level = 0, shift = 0; level < kept; ++level, shift += 2) {
        struct {
            int pitch;
            void* bits;
        } rect;
        ::nfs::platform::render::MapTexture(*slot, level, &rect, ::nfs::platform::render::MapAccess::Write);
        const int size = pitch >> shift;
        ::nfs::CopyBlock(rect.bits, source, size);
        ::nfs::platform::render::UnlockTexture(*slot, level);
        source += size;
    }
    if (owned) {
        ::nfs::memory::runtime::Release(const_cast<unsigned char*>(pixels));
    }
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006ddd90, nfs::render::Init_6ddd90);
NFS_DIAGNOSTIC_CODE(0x006ddd90, nfs::render::Init_6ddd90);
