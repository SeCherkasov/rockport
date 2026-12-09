#include "game/video/decoder/vp6_decoder_routines.h"
#include "game/video/vp6/vp6_frame_filters.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// FilterFrame, EA library unit 16.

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

void Vertical80647b(void* context, unsigned char* at, int stride,
                    int limit) {
    ::nfs::video::Vp6DecoderRoutines::Current().filterVerticalLoopEdge(context, at, stride, limit);
}

void Horizontal80647b(void* context, unsigned char* at, int stride,
                      int limit) {
    ::nfs::video::Vp6DecoderRoutines::Current().filterHorizontalLoopEdge(context, at, stride, limit);
}

}  // namespace

// 0x0080647B, 444 bytes. Copies a frame from `source` to `target` one
// eight-line block row at a time and loop-filters the block edges in the
// copy. The step is [context+0x0C] looked up in the table [0x009C67EC] when
// the mode at +0x00 is at least 2 (signed `jl` at 0x008064A7), else in
// 0x008C4A98; the limit comes from the slot at 0x009C6A80. For the luma
// (+0x78, stride +0x98, [+0x90] columns, [+0x94] rows) and then both
// chroma planes (+0x7C and +0x80, stride +0x9C, half of each count, `shr`)
// the first block row is copied and its vertical edges filtered at 8k - 2;
// every further row is copied, its top edge filtered, and each vertical
// edge filtered before the next block's top edge. Counts compare signed
// (`jle`). Called by 0x007FCD10 and 0x007FCD1E, which do not read eax.
// Cdecl, three stack words, bare `ret`.
void Vp6FrameFilters::FilterLoopFrame(void* context, const unsigned char* source,
                        unsigned char* target) {
    int columns = At<int>(context, 0x90);
    int rows = At<int>(context, 0x94);
    unsigned offset = 0;
    int stride = 0;
    const int quantiser = At<int>(context, 0xc);
    int step;
    if (At<int>(context, 0x0) >= 2) {
        step = Global<const int*>(NFS_AT(bss_009C67EC))[quantiser];
    } else {
        step = reinterpret_cast<const int*>(NFS_AT(rdata_008C4A98))[quantiser];
    }
    const int limit = ::nfs::video::Vp6DecoderRoutines::Current().BuildLoopFilterLimitWord(context, step);
    for (int plane = 0; plane < 3; ++plane) {
        switch (plane) {
        case 0:
            columns = At<int>(context, 0x90);
            rows = At<int>(context, 0x94);
            stride = At<int>(context, 0x98);
            offset = At<unsigned>(context, 0x78);
            break;
        case 1:
            columns = static_cast<int>(At<unsigned>(context, 0x90) >> 1);
            rows = static_cast<int>(At<unsigned>(context, 0x94) >> 1);
            stride = At<int>(context, 0x9c);
            offset = At<unsigned>(context, 0x7c);
            break;
        case 2:
            columns = static_cast<int>(At<unsigned>(context, 0x90) >> 1);
            rows = static_cast<int>(At<unsigned>(context, 0x94) >> 1);
            stride = At<int>(context, 0x9c);
            offset = At<unsigned>(context, 0x80);
            break;
        }
        unsigned char* line = target + offset;
        ::nfs::CopyBlock(line, source + offset,
                         static_cast<unsigned>(stride) << 3);
        if (columns > 1) {
            unsigned char* at = line + 6;
            for (int count = columns - 1; count != 0; --count) {
                Vertical80647b(context, at, stride, limit);
                at += 8;
            }
        }
        offset += static_cast<unsigned>(stride) << 3;
        if (rows > 1) {
            for (int row = rows - 1; row != 0; --row) {
                line = target + offset;
                ::nfs::CopyBlock(line, source + offset,
                                 static_cast<unsigned>(stride) << 3);
                Horizontal80647b(context, line, stride, limit);
                if (columns > 1) {
                    unsigned char* at = line + 8;
                    for (int count = columns - 1; count != 0; --count) {
                        Vertical80647b(context, at - 2, stride, limit);
                        Horizontal80647b(context, at, stride, limit);
                        at += 8;
                    }
                }
                offset += static_cast<unsigned>(stride) << 3;
            }
        }
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0080647b, nfs::video::Vp6FrameFilters::FilterLoopFrame);
NFS_DIAGNOSTIC_CODE(0x0080647b, nfs::video::Vp6FrameFilters::FilterLoopFrame);
