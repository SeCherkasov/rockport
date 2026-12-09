#include "game/video/decoder/vp6_decoder_routines.h"
#include "game/video/vp6/vp6_frame_filters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// FilterPlane, EA library unit 16.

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

// The block-edge filters: 0x00801D44 / 0x008026AA and the ones stored at
// 0x009C6AA4 / 0x009C6AB0 (0x0080200B / 0x00802BEC, set at 0x00801BCD).
// All read seven stack words and end in a bare `ret`.
using BandFilter = decltype(Vp6FrameFilters::FilterBandLow);

// Copies four rows of `stride` bytes, one byte at a time as the original.
void CopyRows_80399d(unsigned char* target, const unsigned char* source,
                     unsigned stride) {
    for (int row = 4; row != 0; --row) {
        if (stride != 0) {
            ::nfs::CopyBytes(target, source, stride);
        }
        target += stride;
        source += stride;
    }
}

}  // namespace

// 0x0080399D, 394 bytes. Filters one plane (0, 1 or 2) of a decoded frame
// from `source` into `target`. With the mode at +0x00 of the context at
// least 2 (signed, `jl` at 0x008039B3) the filter pair is the one stored at
// 0x009C6AB0 plus 0x008026AA, else 0x009C6AA4 plus 0x00801D44. Plane 0 takes
// the stride at +0x98, the band count at +0x94, block count at +0x90, first
// block 0 and offset at +0x78; planes 1 and 2 take the stride at +0x9C,
// halve both counts (`shr`), and start at +0x84 / +0x7C (plane 1) or
// +0x88 + +0x84 / +0x80 (plane 2). The threshold table is the pointer at
// 0x009C67E4 in low mode; in high mode 0x009C67F0 for plane 0, 0x009C67E8
// for planes 1..2 and none above (unsigned `ja` at 0x00803A4E). The first
// four rows are copied as they are; for each further band (count - 1 of
// them, only when the band count is above 1) both cursors step eight rows
// and the stored filter runs, the first block advancing by the block count;
// then four rows at the last cursors plus four rows are copied and the
// direct filter runs once on the last cursors. Called by 0x00803BFC.
// Cdecl, four stack words, bare `ret`.
void Vp6FrameFilters::FilterLegacyPlane(void* context, unsigned char* source,
                        unsigned char* target, unsigned plane) {
    const int* thresholds = nullptr;
    BandFilter* across;
    BandFilter* edges;
    if (At<int>(context, 0x0) >= 2) {
        across = ::nfs::video::Vp6DecoderRoutines::Current().filterBandHigh;
        edges = &FilterBlockEdgesHigh;
    } else {
        across = ::nfs::video::Vp6DecoderRoutines::Current().filterBandLow;
        edges = &FilterBlockEdgesLow;
    }
    unsigned count = At<unsigned>(context, 0x90);
    unsigned stride;
    unsigned bands;
    unsigned first;
    unsigned offset;
    if (plane == 0) {
        stride = At<unsigned>(context, 0x98);
        bands = At<unsigned>(context, 0x94);
        first = 0;
        offset = At<unsigned>(context, 0x78);
    } else {
        stride = At<unsigned>(context, 0x9c);
        count >>= 1;
        bands = At<unsigned>(context, 0x94);
        if (plane == 1) {
            first = At<unsigned>(context, 0x84);
            offset = At<unsigned>(context, 0x7c);
        } else {
            first = At<unsigned>(context, 0x88) + At<unsigned>(context, 0x84);
            offset = At<unsigned>(context, 0x80);
        }
        bands >>= 1;
    }
    unsigned char* from = source + offset;
    unsigned char* to = target + offset;
    if (At<int>(context, 0x0) >= 2) {
        if (plane == 0) {
            thresholds = Global<const int*>(NFS_AT(bss_009C67F0));
        } else if (plane <= 2) {
            thresholds = Global<const int*>(NFS_AT(bss_009C67E8));
        }
    } else {
        thresholds = Global<const int*>(NFS_AT(bss_009C67E4));
    }
    CopyRows_80399d(to, from, stride);
    if (bands > 1) {
        for (unsigned band = bands - 1; band != 0; --band) {
            from += stride * 8u;
            to += stride * 8u;
            across(context, from, to, stride, count, first, thresholds);
            first += count;
        }
    }
    CopyRows_80399d(to + stride * 4u, from + stride * 4u, stride);
    edges(context, from, to, stride, count, first, thresholds);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0080399d, nfs::video::Vp6FrameFilters::FilterLegacyPlane);
NFS_DIAGNOSTIC_CODE(0x0080399d, nfs::video::Vp6FrameFilters::FilterLegacyPlane);
