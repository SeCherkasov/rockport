#include "game/video/vp6/vp6_frame_filters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

namespace nfs::video {
int SetLimit_801d16(void* context);;
}  // namespace nfs::video

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



// PredictFields, EA library unit 16.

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

// 0x00801D16 -- prepares the decoder's filter tables. Cdecl, one word.
using Prepare803d03Fn = int (void* decoder);
// 0x00803B27 -- one band of the plane (BlitRows_803b27 in sweep44.cpp):
// stride, first block index, columns, rows, source, target and the
// threshold table. Cdecl, eight stack words, bare `ret`.
using Band803d03Fn = void(void* decoder, unsigned stride, unsigned first,
                          unsigned columns, unsigned rows,
                          const unsigned char* source, unsigned char* target,
                          unsigned table);

void Band803d03(void* decoder, unsigned stride, unsigned first,
                unsigned columns, unsigned rows, const unsigned char* source,
                unsigned char* target, unsigned table) {
    ::nfs::CodeAt<Band803d03Fn>(0x00803b27u)(decoder, stride, first, columns,
                                             rows, source, target, table);
}

}  // namespace

// 0x00803D03, 305 bytes. Predicts an interlaced frame from `source` into
// `target` (the interlaced sibling of 0x00803BFC). After 0x00801D16 the
// per-block accumulators at [decoder+0x28] are cleared ([+0x8C] words),
// and the luma goes as two fields, each with twice the line +0x98 as
// stride, [+0x90] columns, [+0x94] >> 1 rows and the table word
// 0x009C67F0: the first from +0x78, the second from +0x78 plus one line
// with the accumulator pointer moved on by the first field's blocks
// (([+0x90] * [+0x94]) >> 1 words, unsigned) and put back afterwards. Both
// chroma planes (+0x7C from block [+0x84], +0x80 from block [+0x84] plus
// [+0x88]) take the stride +0x9C, half of each count and 0x009C67E8.
// Called by 0x007FCC70. Cdecl, three stack words, bare `ret`.
void Vp6FrameFilters::PredictFields(void* decoder, const unsigned char* source,
                          unsigned char* target) {
    SetLimit_801d16(decoder);
    void* const sums = At<void*>(decoder, 0x28);
    ::nfs::FillBlock(sums, 0u, At<unsigned>(decoder, 0x8c) << 2);
    const unsigned luma = At<unsigned>(decoder, 0x78);
    Band803d03(decoder, At<unsigned>(decoder, 0x98) << 1, 0,
               At<unsigned>(decoder, 0x90), At<unsigned>(decoder, 0x94) >> 1,
               source + luma, target + luma, Global<unsigned>(NFS_AT(bss_009C67F0)));
    const unsigned rows = At<unsigned>(decoder, 0x94);
    ::nfs::StoreWord<unsigned char*>(
        decoder, 0x28,
        At<unsigned char*>(decoder, 0x28) +
            (((At<unsigned>(decoder, 0x90) * rows) >> 1) << 2));
    const unsigned line = At<unsigned>(decoder, 0x98);
    const unsigned second = At<unsigned>(decoder, 0x78) + line;
    Band803d03(decoder, line << 1, 0, At<unsigned>(decoder, 0x90),
               rows >> 1, source + second, target + second,
               Global<unsigned>(NFS_AT(bss_009C67F0)));
    At<void*>(decoder, 0x28) = sums;
    const unsigned blue = At<unsigned>(decoder, 0x7c);
    Band803d03(decoder, At<unsigned>(decoder, 0x9c),
               At<unsigned>(decoder, 0x84), At<unsigned>(decoder, 0x90) >> 1,
               At<unsigned>(decoder, 0x94) >> 1, source + blue, target + blue,
               Global<unsigned>(NFS_AT(bss_009C67E8)));
    const unsigned red = At<unsigned>(decoder, 0x80);
    Band803d03(decoder, At<unsigned>(decoder, 0x9c),
               At<unsigned>(decoder, 0x88) + At<unsigned>(decoder, 0x84),
               At<unsigned>(decoder, 0x90) >> 1,
               At<unsigned>(decoder, 0x94) >> 1, source + red, target + red,
               Global<unsigned>(NFS_AT(bss_009C67E8)));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00803d03, nfs::video::Vp6FrameFilters::PredictFields);
NFS_DIAGNOSTIC_CODE(0x00803d03, nfs::video::Vp6FrameFilters::PredictFields);
