#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mixed_record_tokens.h"
#include "game/car/render/car_skin_compositor.h"
#include "game/car/render/car_skin_composite_cache.h"
#include "core/field.h"
#include "game/render/textures/texture_images.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// CompositeSkin32, zWorld.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

template <class T>
T& GlobalRef(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// A .rdata word the original names as a float operand.
float Constant(unsigned address) { return *::nfs::OpaqueAt<float>(address); }

void* Object(unsigned address) { return ::nfs::OpaqueAt<unsigned char>(address); }

// The x87 width the original works at between a store and its next use.
long double Wide(float value) { return value; }

void FillDwords(void* destination, unsigned value, unsigned count) {
    __asm__ __volatile__("rep stosl"
                         : "+D"(destination), "+c"(count)
                         : "a"(value)
                         : "memory");
}

using PackColourFn = unsigned(const void* words);
using MixColoursFn = unsigned(const void* colours, const float* weights,
                              int count, int flags);


void RememberTrueColourMarkers(unsigned* pixels, int width, int height) {
    if (Global<int>(NFS_AT(bss_009B0A18)) == 0) {
        FillDwords(Object(NFS_AT_INT(bss_009AF288)), 0, 0x40);

        const unsigned keys[4] = {0xbf0000ffu, 0xbf00ff00u, 0xbfff0000u,
                                  0xbfff00ffu};
        const int total = height * width;
        int offset = 0;
        for (int at = 0; at < total; ++at) {
            int key = 0;
            while (key < 4 && pixels[at] != keys[key]) {
                ++key;
            }
            if (key < 4) {
                const int used =
                    Global<int>(::nfs::Opaque(NFS_AT(bss_009B0A1C)) + static_cast<unsigned>(key) * 4);
                GlobalRef<int>(::nfs::Opaque(NFS_AT(bss_009AF288)) +
                               static_cast<unsigned>(key * 16 + used) * 4) =
                    offset >> 2;
                GlobalRef<int>(::nfs::Opaque(NFS_AT(bss_009B0A1C)) + static_cast<unsigned>(key) * 4) =
                    used + 1;
            }
            offset += 4;
        }
        GlobalRef<int>(NFS_AT_INT(bss_009B0A18)) = 1;
    }

}

// All wide intermediates and float materialization points stay in this phase.
void RepaintTrueColourLayers(void* record, unsigned* pixels, int width, int height) {
    unsigned ground = At<unsigned>(record, 0x04);
    reinterpret_cast<unsigned char*>(&ground)[0] =
        static_cast<unsigned char>(At<unsigned>(record, 0x04) >> 16);
    reinterpret_cast<unsigned char*>(&ground)[2] =
        static_cast<unsigned char>(At<unsigned>(record, 0x04));

    const int span = height * width;
    if (span > 0) {
        FillDwords(pixels, ground, static_cast<unsigned>(span));
    }

    int remaining = At<int>(record, 0x4c);
    if (remaining > 0) {
        unsigned char* layer = static_cast<unsigned char*>(record) + 0x18;
        do {
            if (At<int>(layer, 0x00) != 0) {
                if (At<int>(layer, 0x20) != 0) {
                    unsigned* const words =
                        reinterpret_cast<unsigned*>(layer + 0x24);
                    words[0] =
                        ::nfs::CodeAt<PackColourFn>(0x006beb80u)(&words[0]);
                    words[1] =
                        ::nfs::CodeAt<PackColourFn>(0x006beb80u)(&words[1]);
                    words[2] =
                        ::nfs::CodeAt<PackColourFn>(0x006beb80u)(&words[2]);
                    words[3] =
                        ::nfs::CodeAt<PackColourFn>(0x006beb80u)(&words[3]);
                }

                const unsigned* source = At<const unsigned*>(layer, 0x0c);
                const unsigned char* mask = At<const unsigned char*>(layer, 0x14);
                unsigned* target = pixels;
                const unsigned* const end = source + span;

                while (source < end) {
                    unsigned above = *source;
                    const unsigned weight = mask[1];

                    if (At<int>(layer, 0x20) != 0 && weight != 0) {
                        float parts[4];
                        parts[0] = static_cast<float>(
                            static_cast<long double>(
                                static_cast<int>((above >> 16) & 0xffu)) *
                            Constant(NFS_AT_INT(sharedUnsignedByteNormalizationScale)));
                        parts[1] = static_cast<float>(
                            static_cast<long double>(
                                static_cast<int>((above >> 8) & 0xffu)) *
                            Constant(NFS_AT_INT(sharedUnsignedByteNormalizationScale)));
                        parts[2] = static_cast<float>(
                            static_cast<long double>(
                                static_cast<int>(above & 0xffu)) *
                            Constant(NFS_AT_INT(sharedUnsignedByteNormalizationScale)));
                        // The original writes a dword zero into the fourth
                        // slot; 0.0f is that same word.
                        parts[3] = 0.0f;
                        above = ::nfs::CodeAt<MixColoursFn>(0x0073ae60u)(
                            layer + 0x24, parts, 3, 1);
                    }

                    if (weight > 0x7fu) {
                        *target = above;
                    } else if (weight != 0) {
                        unsigned pair[2];
                        pair[0] = above;
                        pair[1] = *target;

                        // The byte is zero-extended, so the sign fixup the
                        // original carries after `fild` can never run.
                        const long double share =
                            static_cast<long double>(static_cast<int>(weight)) *
                            Constant(NFS_AT_INT(sharedBinaryScaleOneOver128));
                        float weights[2];
                        weights[0] = static_cast<float>(share);
                        weights[1] =
                            static_cast<float>(Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) -
                                               share);
                        if (share > Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
                            weights[0] = 1.0f;
                        }
                        if (weights[1] < Constant(NFS_AT_INT(sharedFloatZero))) {
                            weights[1] = 0.0f;
                        }
                        *target = ::nfs::CodeAt<MixColoursFn>(0x0073ae60u)(
                            pair, weights, 2, 0);
                    }

                    ++source;
                    mask += 4;
                    ++target;
                }
            }
            layer += 0x34;
            --remaining;
        } while (remaining != 0);
    }

}

void RestoreTrueColourMarkers(void* record, unsigned* pixels) {
    unsigned* const keyed = reinterpret_cast<unsigned*>(
        static_cast<unsigned char*>(record) + 0x08);
    for (int key = 0; key < 4; ++key) {
        keyed[key] =
            ::nfs::CodeAt<PackColourFn>(0x006beb80u)(&keyed[key]);
        int index = 0;
        while (index <
               Global<int>(::nfs::Opaque(NFS_AT(bss_009B0A1C)) + static_cast<unsigned>(key) * 4)) {
            pixels[Global<int>(::nfs::Opaque(NFS_AT(bss_009AF288)) +
                               static_cast<unsigned>(key * 16 + index) * 4)] =
                keyed[key];
            ++index;
        }
    }

}

}  // namespace

// 0x0073B010, cdecl, one argument. The repaint of a skin texture: the whole
// surface is filled with the base colour, every layer is blended over it, and
// finally the four keyed colours are stamped back into the pixels that
// carried them.
//
// Only a thirty-two bit surface is handled; anything else answers zero
// without touching the texture.
//
// The key table at 0x009AF288 is built once, on the first call, and the flag
// at 0x009B0A18 says whether it has been. It is a list, per key, of the pixel
// positions that held that key in the surface as it stood before the fill --
// four keys, sixteen slots each, with the per-key length at 0x009B0A1C. The
// four keys are 0xBF0000FF, 0xBF00FF00, 0xBFFF0000 and 0xBFFF00FF, and they
// are written into stack slots first so the comparison can walk them by
// index. The lengths are not cleared here: they start at zero and this runs
// once.
//
// The base colour is the record's word with its first and third bytes
// exchanged -- a red-for-blue swap, written as the original writes it, one
// byte at a time over a copy of the word.
//
// The per-pixel mixing weight is byte one of the mask word. Above 0x7F the
// layer wins outright; at zero the pixel is left alone; in between the two
// colours are mixed by a weight that is clamped at both ends. The clamps are
// on the two slots and not on the value on the x87 stack: the original
// overwrites the slot with the literal 1.0f or 0.0f, and the wider value it
// still holds is dropped, so a clamp is exact and not a rounding of one.
int CarSkinCompositor::ComposeTrueColour(SkinCompositeRecord* packet) {
    void* const record = packet;
    void* const texture = At<void*>(record, 0x00);
    if (texture == nullptr || At<unsigned char>(texture, 0x4a) != 0x20) {
        return 0;
    }

    unsigned* const pixels = static_cast<unsigned*>(
        ::nfs::render::TextureImages::Lock(
            *static_cast<::nfs::render::TextureImageTarget*>(texture)));
    const int width = At<short>(texture, 0x44);
    const int height = At<short>(texture, 0x46);

    RememberTrueColourMarkers(pixels, width, height);

    RepaintTrueColourLayers(record, pixels, width, height);

    RestoreTrueColourMarkers(record, pixels);

    ::nfs::render::TextureImages::Unlock(*static_cast<::nfs::render::TextureImageTarget*>(texture));
    return 1;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0073b010, nfs::car::CarSkinCompositor::ComposeTrueColour);
NFS_DIAGNOSTIC_CODE(0x0073b010, nfs::car::CarSkinCompositor::ComposeTrueColour);
