#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mixed_record_tokens.h"
#include "game/world/legacy/palette_quantizer_state.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "game/world/roads/trackstreamer.h"
#include "game/car/render/car_skin_compositor.h"
#include "game/car/render/car_skin_composite_cache.h"
#include "game/world/streaming/track_streaming_completion.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "core/fill.h"
#include "game/render/textures/texture_images.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::memory {
unsigned HeapTotalFree(unsigned pool_index);
using HeapTotalFreeFn = unsigned(unsigned pool_index);
}  // namespace nfs::memory

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void HeapFree(void* block);
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory
namespace nfs::sweep41 {
int inxsearch(int first, int key, int third, int fourth);
void inxbuild();
}  // namespace nfs::sweep41
namespace nfs::world {
void Learn_73c260();
}  // namespace nfs::world



// The eight-bit skin compositor, zWorld.obj. Its only caller is
// CarSkinCompositor::Compose (0x00749520), which picks it
// for a skin of format 8; the 32-bit counterpart is 0x0073B010
// (world/compositeskin32.cpp). The quantiser it drives -- initnet,
// learn, inxbuild, inxsearch -- lives in world/objects.cpp,
// world/neuquant.cpp and world/worldhelpers.cpp.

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

// A .rdata float the original names as an x87 operand.
float Constant(unsigned address) { return *::nfs::OpaqueAt<float>(address); }

// 0x006BEDC0 -- lock the palette; thiscall, `ret 0x4`.
using LockPalette748ad0Fn = unsigned* NFS_THISCALL(void* texture, int level);
// 0x00464080 bLargestMalloc, 0x00464050 bCountFreeMemory; cdecl, read as
// signed (`jle`).
using Room748ad0Fn = unsigned (unsigned flags);
// 0x00465A70 Heap_Alloc and 0x004655F0 Heap_Free; cdecl.
using Alloc748ad0Fn = void*(unsigned size, unsigned flags);
using Free748ad0Fn = void(void* block);
// 0x007303D0 / 0x00730BF0 -- TrackStreamer: loading in progress (answer
// dropped) and make space in the pool; thiscall, `ret` / `ret 0x8`.
// 0x0073AE60 GetBlendColour; cdecl, four words.
using Blend748ad0Fn = unsigned(const void* colours, const float* weights,
                               int count, int largest);
// 0x0073BC00 initnet; cdecl, four words.
using InitNet748ad0Fn = void(void* picture, int length, int size,
                             int sample);
// 0x0073C260 learn and 0x0073BCD0 inxbuild; cdecl, no words.
using Plain748ad0Fn = void();
// 0x0073BE00 inxsearch; cdecl, four words, index in eax.
using Search748ad0Fn = int(int first, int second, int third, int fourth);


void RememberIndexedMarkers(unsigned char* image, unsigned char* end,
                            unsigned* palette, int* counts, int* marks,
                            int height, int width) {
    if (Global<int>(NFS_AT(bss_009B0A18)) == 0) {
        // 0x00748C6B..0x00748D3C, first call only: find the four marker
        // colours in the palette, remember (up to 16 each) the pixels
        // that carry them as 1..4 and clear every other pixel.
        const unsigned keys[4] = {0xbf0000ffu, 0xbf00ff00u, 0xbfff0000u,
                                  0xbfff00ffu};
        int found[4] = {-1, -1, -1, -1};
        for (int k = 0; k < 4; ++k) {
            for (int j = 0; j < 0x100; ++j) {
                if (palette[j] == keys[k]) {
                    found[k] = j;
                    break;
                }
            }
        }
        ::nfs::FillWords(reinterpret_cast<void*>(NFS_AT(bss_009AF288)), 0u, 0x40u);
        int index = 0;
        for (unsigned char* pixel = image; pixel < end; ++pixel, ++index) {
            const int value = *pixel;
            int k = 0;
            while (k < 4 && value != found[k]) {
                ++k;
            }
            if (k < 4) {
                *pixel = static_cast<unsigned char>(k + 1);
                const int slot = counts[k];
                marks[k * 16 + slot] = index;
                counts[k] = slot + 1;
            } else {
                *pixel = 0;
            }
        }
        Global<int>(NFS_AT(bss_009B0A18)) = 1;
    } else {
        // 0x00748D3E: the image goes to zero.
        ::nfs::FillBlock(image, 0u,
                         static_cast<unsigned>(height * width));
    }

}

// Keep the complete colour-weight chains and their existing float stores here.
void BlendAndPublishIndexedLayers(unsigned* params, unsigned base_colour,
                                  unsigned char* skin,
                                  unsigned char* image, unsigned char* end,
                                  unsigned* palette, unsigned char* spots,
                                  unsigned* blends, void* second, int count,
                                  int& pending, unsigned char** picture_at,
                                  unsigned char** mask_at) {
    Blend748ad0Fn* const blend = ::nfs::CodeAt<Blend748ad0Fn>(0x0073ae60u);
    // 0x00748D5F: palette entries 0..4 are the base colours.
    palette[0] = base_colour;
    palette[1] = params[2];
    palette[2] = params[3];
    palette[3] = params[4];
    palette[4] = params[5];
    unsigned cursor = 5;

    // 0x00748DA0..0x00748F7D: every pixel against every named layer.
    for (unsigned char* pixel = image; pixel < end; ++pixel) {
        unsigned current = palette[*pixel];
        for (int i = 0; i < count; ++i) {
            unsigned* const layer = params + 6 + i * 13;
            if (layer[0] == 0u) {
                continue;
            }
            unsigned char* const at = picture_at[i];
            const unsigned char index = *at;
            unsigned colour = reinterpret_cast<unsigned*>(layer[4])[index];
            const unsigned alpha =
                reinterpret_cast<unsigned char*>(layer[6])[*mask_at[i] * 4u +
                                                            2u];
            // 0x00748E10..0x00748E7E: a layer with colours takes its
            // colour from them, weighted by the channels of its own.
            if (layer[8] != 0u && alpha != 0u) {
                float weights[4];
                weights[0] = static_cast<float>(colour & 0xffu) *
                             Constant(NFS_AT(sharedUnsignedByteNormalizationScale));
                weights[1] = static_cast<float>((colour >> 8) & 0xffu) *
                             Constant(NFS_AT(sharedUnsignedByteNormalizationScale));
                weights[2] = static_cast<float>((colour >> 16) & 0xffu) *
                             Constant(NFS_AT(sharedUnsignedByteNormalizationScale));
                weights[3] = 0.0f;
                colour = blend(layer + 9, weights, 3, 1);
            }
            if (alpha > 0x7fu) {
                // 0x00748E86: opaque -- the layer's own index past the
                // five base colours.
                *pixel = static_cast<unsigned char>(index + 5);
                current = colour;
            } else if (alpha != 0u) {
                // 0x00748EA0..0x00748F49: translucent -- blend with the
                // current colour and queue the pixel as 0xFF.
                float share[2];
                const long double wide =
                    static_cast<long double>(alpha) * Constant(NFS_AT(sharedBinaryScaleOneOver128));
                share[0] = static_cast<float>(wide);
                if (wide > Constant(NFS_AT(sharedUnitAndBaseInterface))) {
                    share[0] = 1.0f;
                }
                share[1] = static_cast<float>(
                    static_cast<long double>(Constant(NFS_AT(sharedUnitAndBaseInterface))) -
                    share[0]);
                unsigned pair[2] = {colour, current};
                const int offset =
                    static_cast<int>(at - reinterpret_cast<unsigned char*>(
                                              layer[3]));
                const int stride = At<short>(skin, 0x44);
                const int column = offset % stride;
                const int row = offset / stride;
                const unsigned mixed = blend(pair, share, 2, 0);
                blends[pending] = mixed;
                At<short>(spots, pending * 4) = static_cast<short>(column);
                At<short>(spots, pending * 4 + 2) = static_cast<short>(row);
                ++pending;
                if (pending >= 0xc000) {
                    pending = pending - 1;
                }
                *pixel = 0xff;
            }
            ++mask_at[i];
            picture_at[i] = at + 1;
        }
    }

    // 0x00748F83..0x007490A1: each layer's palette joins the skin's, as it
    // is or through the layer colours, and both layer palettes are
    // swizzled back.
    for (int i = 0; i < count; ++i) {
        unsigned* const layer = params + 6 + i * 13;
        const unsigned* const source =
            reinterpret_cast<const unsigned*>(layer[4]);
        if (layer[8] == 0u) {
            const int entries = static_cast<int>(layer[7]);
            if (entries > 0) {
                ::nfs::CopyWords(palette + cursor, source,
                                 static_cast<unsigned>(entries));
            }
        } else {
            for (int j = 0; j < static_cast<int>(layer[7]); ++j) {
                const unsigned colour = source[j];
                float weights[4];
                weights[0] = static_cast<float>(colour & 0xffu) *
                             Constant(NFS_AT(sharedUnsignedByteNormalizationScale));
                weights[1] = static_cast<float>((colour >> 8) & 0xffu) *
                             Constant(NFS_AT(sharedUnsignedByteNormalizationScale));
                weights[2] = static_cast<float>((colour >> 16) & 0xffu) *
                             Constant(NFS_AT(sharedUnsignedByteNormalizationScale));
                weights[3] = 0.0f;
                palette[cursor + j] = blend(layer + 9, weights, 3, 1);
            }
        }
        cursor += layer[7];
    }

    if (pending != 0) {
        const int room = 0xff - static_cast<int>(cursor);
        if (pending < room) {
            // 0x007490C2..0x00749113: room for every queued colour.
            for (int i = 0; i < pending; ++i) {
                const int row = At<short>(spots, i * 4 + 2);
                const int column = At<short>(spots, i * 4);
                image[row * At<short>(skin, 0x44) + column] =
                    static_cast<unsigned char>(cursor + i);
                palette[cursor + i] = blends[i];
            }
        } else {
            // 0x00749118..0x007491E6: quantise the queued colours down to
            // the free entries; the network records (five words from
            // 0x009AF388) lose four bits and learn their index.
            ::nfs::CodeAt<InitNet748ad0Fn>(0x0073bc00u)(second, pending * 4, room,
                                                 0x14);
            ::nfs::Named<Plain748ad0Fn>(&::nfs::world::Learn_73c260)();
            int* const network = ::nfs::OpaqueAt<int>(::nfs::world::PaletteQuantizerState::Address(::nfs::world::PaletteQuantizerState::Second));
            const int size = Global<int>(::nfs::world::PaletteQuantizerState::CountAddress());
            for (int i = 0; i < size; ++i) {
                int* const record = network + i * 5;
                record[-1] >>= 4;
                record[0] >>= 4;
                record[1] >>= 4;
                record[2] >>= 4;
                record[3] = i;
            }
            for (int i = 0; i < room; ++i) {
                const int* const record = network + i * 5;
                unsigned char b0 = 0;
                unsigned char b1 = 0;
                unsigned char b2 = 0;
                unsigned char b3 = 0;
                if (static_cast<int>(reinterpret_cast<unsigned>(record)) >=
                        static_cast<int>(::nfs::Opaque(::nfs::world::PaletteQuantizerState::Address(::nfs::world::PaletteQuantizerState::Second))) &&
                    i < Global<int>(::nfs::world::PaletteQuantizerState::CountAddress())) {
                    b1 = static_cast<unsigned char>(record[0]);
                    b2 = static_cast<unsigned char>(record[1]);
                    b0 = static_cast<unsigned char>(record[-1]);
                    b3 = static_cast<unsigned char>(record[2]);
                }
                palette[cursor + i] = static_cast<unsigned>(b3) << 24 |
                                      static_cast<unsigned>(b2) << 16 |
                                      static_cast<unsigned>(b1) << 8 | b0;
            }
            ::nfs::Named<Plain748ad0Fn>(&::nfs::sweep41::inxbuild)();
            // 0x007491F5..0x00749265: every queued pixel still 0xFF gets
            // the nearest entry, or zero when the search lands past the
            // free ones.
            for (int i = 0; i < pending; ++i) {
                unsigned char* const at =
                    image +
                    At<short>(spots, i * 4 + 2) * At<short>(skin, 0x44) +
                    At<short>(spots, i * 4);
                if (*at == 0xffu) {
                    const unsigned colour = blends[i];
                    const int nearest = ::nfs::Named<Search748ad0Fn>(&::nfs::sweep41::inxsearch)(
                        static_cast<int>(colour & 0xffu),
                        static_cast<int>((colour >> 8) & 0xffu),
                        static_cast<int>((colour >> 16) & 0xffu),
                        static_cast<int>(colour >> 24));
                    *at = nearest < room
                              ? static_cast<unsigned char>(cursor + nearest)
                              : 0;
                }
            }
        }
    }

}

}  // namespace

// 0x00748AD0, 2109 bytes. Composites the layers of an eight-bit skin into
// its image and palette. cdecl on the parameter block CompositeSkin builds
// (skin, the base colour five times, one 13-word layer, the layer count),
// bare `ret`, answer 1 or 0.
//
// A frame note: the two per-layer cursor arrays sit at [esp+0x38] and
// [esp+0x40] with room for two layers, and their second entries share
// slots with width/height and with the main loop's colour and index. The
// block has room for one layer only, so the count is at most one and the
// sharing never shows; the cursors are written here as their own arrays.
int CarSkinCompositor::ComposeIndexed(SkinCompositeRecord* packet) {
    unsigned* const params = reinterpret_cast<unsigned*>(packet);
    unsigned char* const skin = reinterpret_cast<unsigned char*>(params[0]);
    const unsigned base_colour = params[1];
    const int count = static_cast<int>(params[19]);
    // 0x00748AD0..0x00748AFE: no skin, or not format 8 -- zero.
    if (skin == nullptr || skin[0x4a] != 8u) {
        return 0;
    }

    Room748ad0Fn* const largest = ::nfs::CodeAt<Room748ad0Fn>(0x00464080u);
    Alloc748ad0Fn* const alloc = ::nfs::Named<Alloc748ad0Fn>(&::nfs::memory::HeapAlloc);

    unsigned char* const image =
        static_cast<unsigned char*>(::nfs::render::TextureImages::Lock(
            *reinterpret_cast<::nfs::render::TextureImageTarget*>(skin)));
    unsigned* const palette =
        ::nfs::CodeAt<LockPalette748ad0Fn>(0x006bedc0u)(skin, 1);
    const int width = At<short>(skin, 0x44);
    const int height = At<short>(skin, 0x46);

    // 0x00748B2D..0x00748BEC: two 0x30000-byte buffers from the first pool
    // that has a block over 0x60180 -- the current one (0x00904A00) with
    // 0x40, pool 0 with 0x40, pool 7; failing all, pool 7 once the track
    // streamer has made room, unless the free total is too small.
    void* first;
    void* second;
    if (largest(NFS_OBJ(carStreamingHeapWord)) > 0x60180) {
        first = alloc(0x30000u, (NFS_OBJ(carStreamingHeapWord) & 0xfu) | 0x40u);
        second =
            alloc(0x30000u, (NFS_OBJ(carStreamingHeapWord) & 0xfu) | 0x40u);
    } else if (largest(0u) > 0x60180) {
        first = alloc(0x30000u, 0x40u);
        second = alloc(0x30000u, 0x40u);
    } else {
        if (!(largest(7u) > 0x60180)) {
            if (::nfs::Named<::nfs::memory::HeapTotalFreeFn>(&::nfs::memory::HeapTotalFree)(7u) <= 0x60180) {
                // 0x007492F3: unlock and fail.
                ::nfs::render::TextureImages::Unlock(
                    *reinterpret_cast<::nfs::render::TextureImageTarget*>(skin));
                return 0;
            }
            void* const streamer = &::nfs::world::TrackStreamer::Current();
            ::nfs::world::TrackLoadingInProgress(streamer);
            ::nfs::world::MakeTrackStreamingSpace(static_cast<::nfs::world::TrackStreamer*>(streamer), 0x60180, 1u);
        }
        first = alloc(0x30000u, 7u);
        second = alloc(0x30000u, 7u);
    }
    // The first buffer holds (column, row) word pairs, the second the
    // blended colours, one entry per pixel that needs a new colour.
    unsigned char* const spots = static_cast<unsigned char*>(first);
    unsigned* const blends = static_cast<unsigned*>(second);

    unsigned char* const end = image + height * width;
    int pending = 0;

    // 0x00748C01..0x00748C58: start the image and mask cursors of every named layer.
    unsigned char* picture_at[2] = {nullptr, nullptr};
    unsigned char* mask_at[2] = {nullptr, nullptr};
    for (int i = 0; i < count; ++i) {
        unsigned* const layer = params + 6 + i * 13;
        if (layer[0] != 0u) {
            picture_at[i] = reinterpret_cast<unsigned char*>(layer[3]);
            mask_at[i] = reinterpret_cast<unsigned char*>(layer[5]);
        }
    }

    int* const counts = ::nfs::OpaqueAt<int>(NFS_AT(bss_009B0A1C));
    int* const marks = ::nfs::OpaqueAt<int>(NFS_AT(bss_009AF288));
    RememberIndexedMarkers(image, end, palette, counts, marks, height, width);

    BlendAndPublishIndexedLayers(params, base_colour, skin, image, end, palette, spots,
                                 blends, second, count, pending, picture_at, mask_at);

    // 0x00749267..0x007492C3: free the buffers and put the marker pixels
    // back as 1..4.
    Free748ad0Fn* const release = ::nfs::Named<Free748ad0Fn>(&::nfs::memory::HeapFree);
    release(first);
    release(second);
    for (int k = 0; k < 4; ++k) {
        for (int j = 0; j < counts[k]; ++j) {
            image[marks[k * 16 + j]] = static_cast<unsigned char>(k + 1);
        }
    }
    ::nfs::render::TextureImages::Unlock(
        *reinterpret_cast<::nfs::render::TextureImageTarget*>(skin));
    return 1;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00748ad0, nfs::car::CarSkinCompositor::ComposeIndexed);
NFS_DIAGNOSTIC_CODE(0x00748ad0, nfs::car::CarSkinCompositor::ComposeIndexed);
