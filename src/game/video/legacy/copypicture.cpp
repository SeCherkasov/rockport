#include "game/video/vp6/vp6_frame_filters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/win32/strmtrap.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep44 {
int DecodeMagnitude_808c12(void* self);
void NormaliseCounts_808a53(void* self);
}  // namespace nfs::sweep44
namespace nfs::video {
int DecodeBit_806f24(void* coder, unsigned probability);
}  // namespace nfs::video



namespace nfs::video {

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

// 0x007FE7F5, 253 bytes. Copy one decoded picture into the three planes of
// the target at `offset`: the luma plane from frame +0x18 (width +0x0,
// rows +0x4, stride +0x8) into target +0x78 with stride +0x98, then both
// chroma planes from frame +0x1C and +0x20 (width +0xC, rows +0x10, stride
// +0x14) into target +0x7C and +0x80 with stride +0x9C. Each row is a byte
// copy in MSVC's dword-then-byte shape. Finish with 0x007FE49D.
// cdecl, bare ret.
void CopyPicture_7fe7f5(void* target, void* frame, unsigned offset) {
    using FinishFn = void(void*, unsigned);
    const unsigned char* source = At<const unsigned char*>(frame, 0x18);
    unsigned char* destination = At<unsigned char*>(target, 0x78) + offset;
    for (int row = 0; row < At<int>(frame, 0x4); ++row) {
        ::nfs::CopyBlock(destination, source, At<unsigned>(frame, 0x0));
        source += At<unsigned>(frame, 0x8);
        destination += At<unsigned>(target, 0x98);
    }
    source = At<const unsigned char*>(frame, 0x1c);
    destination = At<unsigned char*>(target, 0x7c) + offset;
    for (int row = 0; row < At<int>(frame, 0x10); ++row) {
        ::nfs::CopyBlock(destination, source, At<unsigned>(frame, 0xc));
        source += At<unsigned>(frame, 0x14);
        destination += At<unsigned>(target, 0x9c);
    }
    source = At<const unsigned char*>(frame, 0x20);
    destination = At<unsigned char*>(target, 0x80) + offset;
    for (int row = 0; row < At<int>(frame, 0x10); ++row) {
        ::nfs::CopyBlock(destination, source, At<unsigned>(frame, 0xc));
        source += At<unsigned>(frame, 0x14);
        destination += At<unsigned>(target, 0x9c);
    }
    ::nfs::CodeAt<FinishFn>(0x007fe49du)(target, offset);
}

// 0x00818542, 175 bytes. Pick the joining routine for two positions
// `first` and `second` of a row `span` wide: their distance is taken as
// |second - first| by the sign of the difference, `low` is the lesser.
// Distance 1 goes to 0x00818240 with the style `inner`, distance `span` to
// 0x008182A6 with the style `outer` (styles are 32-byte records from
// 0x0090B770); distance span - 1 and span + 1 go to 0x0081830A with both
// styles, the first from low - 1. Anything else answers the distance.
// The callees' answers pass through. cdecl, bare ret.
unsigned Join_818542(unsigned first, unsigned second, unsigned base,
                     unsigned span, unsigned inner, unsigned outer) {
    using EdgeFn = unsigned(unsigned, unsigned, unsigned, unsigned, unsigned,
                            unsigned, const void*);
    using CornerFn = unsigned(unsigned, unsigned, unsigned, const void*,
                              const void*);
    unsigned distance = second - first;
    unsigned low = first;
    if (static_cast<int>(distance) < 0) {
        distance = first - second;
        low = second;
    }
    if (distance == 1)
        return ::nfs::CodeAt<EdgeFn>(0x00818240u)(low, base, span, 1, 8, 8,
                                                  ::nfs::video::SimdFilterConstants().sse2Prediction.TwoTap(inner));
    if (distance == span)
        return ::nfs::CodeAt<EdgeFn>(0x008182a6u)(low, base, span, span, 8,
                                                  8, ::nfs::video::SimdFilterConstants().sse2Prediction.TwoTap(outer));
    if (distance == span - 1)
        return ::nfs::CodeAt<CornerFn>(0x0081830au)(
            low - 1, base, span, ::nfs::video::SimdFilterConstants().sse2Prediction.TwoTap(inner),
            ::nfs::video::SimdFilterConstants().sse2Prediction.TwoTap(outer));
    if (distance == span + 1)
        return ::nfs::CodeAt<CornerFn>(0x0081830au)(
            low, base, span, ::nfs::video::SimdFilterConstants().sse2Prediction.TwoTap(inner),
            ::nfs::video::SimdFilterConstants().sse2Prediction.TwoTap(outer));
    return distance;
}

// 0x00808CD4, 218 bytes. Read the three 20-byte colour sets at +0x730 from
// the bit reader at +0x150. For each set, a flag (0x00806F24, code 0xAE)
// selects a preset: the number 0x00801332 reads (argument 4) plus 16 per
// set picks a 20-byte row of the table the original addresses as
// 0x008C5549 + 20 * row, whose byte pairs fill the upper and lower
// halves of the set. A second flag (code 0xFE) adds a delta from
// 0x00808C12 to each of the ten bytes of both halves, clamped to 0..255 by
// the sign of the sum. Finish with 0x00808A53. cdecl, bare ret.
void ReadColours_808cd4(unsigned char* decoder) {
    using FlagFn = int(void*, unsigned);
    using BitsFn = unsigned (void*, unsigned);
    using DeltaFn = int(void*);
    using FinishFn = void(void*);
    unsigned char* set = decoder + 0x730;
    for (int base = 0; base < 0x30; base += 0x10, set += 0x14) {
        if (::nfs::Named<FlagFn>(&::nfs::video::DecodeBit_806f24)(decoder + 0x150, 0xae) != 0) {
            const int row =
                ::nfs::CodeAt<BitsFn>(0x00801332u)(decoder + 0x150, 4) + base;
            const unsigned char* pair = ::nfs::Opaque(
                reinterpret_cast<const unsigned char*>(NFS_AT(rdata_008C5540, 0x9) + row * 20));
            for (int i = 0; i < 10; ++i) {
                set[i + 0xa] = pair[i * 2 - 1];
                set[i] = pair[i * 2];
            }
        }
        if (::nfs::Named<FlagFn>(&::nfs::video::DecodeBit_806f24)(decoder + 0x150, 0xfe) == 0)
            continue;
        for (int i = 0; i < 10; ++i) {
            int value =
                ::nfs::Named<DeltaFn>(&::nfs::sweep44::DecodeMagnitude_808c12)(decoder) + set[i + 0xa];
            if (value < 0)
                value = 0;
            else if (value > 0xff)
                value = 0xff;
            set[i + 0xa] = static_cast<unsigned char>(value);
            value = ::nfs::Named<DeltaFn>(&::nfs::sweep44::DecodeMagnitude_808c12)(decoder) + set[i];
            if (value < 0)
                value = 0;
            else if (value > 0xff)
                value = 0xff;
            set[i] = static_cast<unsigned char>(value);
        }
    }
    ::nfs::Named<FinishFn>(&::nfs::sweep44::NormaliseCounts_808a53)(decoder);
}

// 0x00803BFC, 263 bytes. Reconstruct one picture: clear the +0x8C words
// of the work area at +0x28 (MSVC's dword-then-byte fill), run 0x00801D16
// from version 2 on (+0x0), and from version 5 on predict the three planes
// with 0x00803B27 -- luma from +0x78 with stride +0x98, size +0x90 x +0x94
// and the table word 0x009C67F0, both chroma planes from +0x7C and +0x80
// with stride +0x9C, half the size and 0x009C67E8 -- each offset by the
// `current` and `reference` positions. Older versions take the three
// planes through 0x0080399D instead. cdecl, bare ret.
void Predict_803bfc(int* decoder, unsigned current, unsigned reference) {
    using PrepareFn = int (void*);
    using PlaneFn = void(void*, unsigned, unsigned, unsigned, unsigned,
                         unsigned, unsigned, unsigned);
    ::nfs::FillBlock(At<void*>(decoder, 0x28), 0u,
                     At<unsigned>(decoder, 0x8c) * 4);
    if (decoder[0] >= 2)
        ::nfs::CodeAt<PrepareFn>(0x00801d16u)(decoder);
    if (decoder[0] < 5) {
        auto* const from = reinterpret_cast<unsigned char*>(current);
        auto* const to = reinterpret_cast<unsigned char*>(reference);
        for (unsigned plane = 0; plane != 3; ++plane)
            Vp6FrameFilters::FilterLegacyPlane(decoder, from, to, plane);
        return;
    }
    const unsigned luma = At<unsigned>(decoder, 0x78);
    ::nfs::CodeAt<PlaneFn>(0x00803b27u)(
        decoder, At<unsigned>(decoder, 0x98), 0, At<unsigned>(decoder, 0x90),
        At<unsigned>(decoder, 0x94), luma + current, luma + reference,
        Global<unsigned>(NFS_AT(bss_009C67F0)));
    const unsigned blue = At<unsigned>(decoder, 0x7c);
    ::nfs::CodeAt<PlaneFn>(0x00803b27u)(
        decoder, At<unsigned>(decoder, 0x9c), 0,
        At<unsigned>(decoder, 0x90) >> 1, At<unsigned>(decoder, 0x94) >> 1,
        blue + current, blue + reference, Global<unsigned>(NFS_AT(bss_009C67E8)));
    const unsigned red = At<unsigned>(decoder, 0x80);
    ::nfs::CodeAt<PlaneFn>(0x00803b27u)(
        decoder, At<unsigned>(decoder, 0x9c), 0,
        At<unsigned>(decoder, 0x90) >> 1, At<unsigned>(decoder, 0x94) >> 1,
        red + current, red + reference, Global<unsigned>(NFS_AT(bss_009C67E8)));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fe7f5, nfs::video::CopyPicture_7fe7f5);
NFS_DIAGNOSTIC_CODE(0x007fe7f5, nfs::video::CopyPicture_7fe7f5);
NFS_BIND_CODE(0x00818542, nfs::video::Join_818542);
NFS_DIAGNOSTIC_CODE(0x00818542, nfs::video::Join_818542);
NFS_BIND_CODE(0x00808cd4, nfs::video::ReadColours_808cd4);
NFS_DIAGNOSTIC_CODE(0x00808cd4, nfs::video::ReadColours_808cd4);
NFS_BIND_CODE(0x00803bfc, nfs::video::Predict_803bfc);
NFS_DIAGNOSTIC_CODE(0x00803bfc, nfs::video::Predict_803bfc);
