#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
void BlendRow16_7f9420(const unsigned char* upper, const unsigned char* lower, unsigned char* out, const unsigned char* end);
void ConvertRow16_7f9227(const unsigned char* luma, const unsigned char* first, const unsigned char* second, unsigned char* out, const unsigned char* end);
void ConvertRowDoubled16_7f92cd(const unsigned char* luma, const unsigned char* first, const unsigned char* second, unsigned char* out, const unsigned char* end);
void ConvertRow_7f91bd(const unsigned char* luma, const unsigned char* first, const unsigned char* second, unsigned char* out, const unsigned char* end);
void EmitRow16_7f939e(const unsigned char* source, unsigned char* out, const unsigned char* end);
void Setup_7f9533(int wide);
}  // namespace nfs::video



// 0x007F95C3, 841 bytes -- the one entry point that turns three decoded planes
// into a surface. Which of five row routines runs is the mode, and the head of
// the body is nothing but the refusals: eight numbered answers, of which zero
// is the only one that means the surface was written.
//
// cdecl, bare `ret`, nine stack arguments: the three planes, the luma stride,
// the width in samples, the number of rows, the surface and its stride, and
// the mode. The answers are
//
//   1 -- the mode is not one of the eight,
//   2 -- the luma stride is odd,
//   3 -- the surface stride is not aligned for the mode,
//   4 -- the surface itself is not, and cannot be nudged into line,
//   5 -- mode seven cannot do a row wider than 0x400 samples,
//   0 -- either nothing to do, or done.
//
// The alignment the mode wants is eight bytes for mode one and four for the
// rest. A surface that is off by exactly half of that is nudged forward by
// half and loses one sample from the width -- which is why the width is cut to
// an even number afterwards and not before.
//
// The chroma planes are read at half the luma stride and advance only on odd
// rows; the red plane is followed by the distance between the two chroma
// arguments rather than by a cursor of its own, exactly as the original does.
//
// The routines at 0x007F91BD, 0x007F9227, 0x007F92CD, 0x007F939E and
// 0x007F9420 work in MMX registers, so every path that reaches one ends in
// `emms` -- including the path where there were no rows to do. Mode zero is
// the exception: 0x007F9173 (ours, nfs::video::Pack_7f9173) is plain integer
// code and the original leaves no `emms` behind it.
//
// Two of the helpers take their argument outside the stack. 0x007F94CC reads
// `edi` as its first instruction and nothing else, so the call goes through
// NFS_PASS_EDI_CDECL_R; 0x007F9533 takes its one word on the stack and passes
// edi=1 into 0x007F94CC itself.
//
// Modes six and seven put out two rows for every row they read: the previous
// row goes out as it is, and the row between it and the current one is the
// blend of the two. The previous row lives in one of the two scratch buffers
// at 0x009BDDF0 and 0x009BEE10, and the two swap every turn. The first turn
// finds the same row in both -- the original decodes row zero into the first
// buffer before the loop and again into the second inside it -- so the top
// edge comes out doubled, which is what the original does.

namespace nfs::video {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007F9173 -- ours; nfs::video::Pack_7f9173.
using RowFn = void(const unsigned char*, const unsigned char*,
                   const unsigned char*, unsigned char*, const unsigned char*);
// 0x007F939E -- one row out of one scratch buffer.
using EmitFn = void(const unsigned char*, unsigned char*, const unsigned char*);
// 0x007F9420 -- one row out of the blend of two scratch buffers.
using BlendFn = void(const unsigned char*, const unsigned char*, unsigned char*,
                     const unsigned char*);
// 0x007F9533 -- picks the pair of colour words the loops below flip between.
using SetupFn = void(int);

// 0x007F94CC -- flips two tables over when the word at 0x009BFE18 is not the
// one it is handed. The argument arrives in edi and there is none on the
// stack.
NFS_PASS_EDI_CDECL_R(0, void, FlipTables_7f94cc,
                     ([[maybe_unused]] int wanted), 0x007f94ccu);

// The pair of words the two-row loops flip the working colour with after every
// row.
inline void FlipWorkingColour() {
    NFS_OBJ(bss_009BEE08, .field_00) ^= NFS_OBJ(bss_009BEDF8);
    NFS_OBJ(bss_009BEE08, .field_04) ^= NFS_OBJ(bss_009BEDFC);
}

inline void EndMmx() { __asm__ __volatile__("emms"); }

}  // namespace

int BlendPlanesToSurface_7f95c3(const unsigned char* luma,
                                const unsigned char* blue,
                                const unsigned char* red, int lumaStride,
                                int width, int rows, unsigned char* surface,
                                int surfaceStride, unsigned mode) {
    if (mode > 7u) {
        return 1;
    }
    if ((lumaStride & 1) != 0) {
        return 2;
    }

    unsigned char* out = surface;
    int samples;
    if (mode == 1u) {
        if ((surfaceStride & 7) != 0) {
            return 3;
        }
        if ((reinterpret_cast<unsigned>(surface) & 7u) != 0u) {
            if ((reinterpret_cast<unsigned>(surface) & 3u) != 0u) {
                return 4;
            }
            out = surface + 4;
            samples = width - 1;
        } else {
            samples = width;
        }
    } else {
        if ((surfaceStride & 3) != 0) {
            return 3;
        }
        if ((reinterpret_cast<unsigned>(surface) & 3u) != 0u) {
            if ((reinterpret_cast<unsigned>(surface) & 1u) != 0u) {
                return 4;
            }
            out = surface + 2;
            samples = width - 1;
        } else {
            samples = width;
        }
    }

    samples &= ~1;
    if (mode == 7u && samples > 0x400) {
        return 5;
    }
    if (samples < 2) {
        return 0;
    }
    if (rows < 1) {
        return 0;
    }

    const int halfStride = lumaStride >> 1;
    const unsigned char* lumaRow = luma;
    const unsigned char* chromaRow = blue;
    const int rowBytes =
        (mode == 0u || mode == 2u || mode == 3u) ? samples * 2 : samples * 4;

    // The distance between the two chroma planes, taken once. The red cursor is
    // the blue one plus this and is never kept apart.
    const int redAway = static_cast<int>(red - blue);

    switch (mode) {
        case 0u:
            for (int row = 0; row < rows; ++row) {
                ::nfs::CodeAt<RowFn>(0x007f9173u)(lumaRow, chromaRow,
                                                  chromaRow + redAway, out,
                                                  out + rowBytes);
                lumaRow += lumaStride;
                if ((row & 1) != 0) {
                    chromaRow += halfStride;
                }
                out += surfaceStride;
            }
            return 0;

        case 1u:
            FlipTables_7f94cc(0);
            for (int row = 0; row < rows; ++row) {
                ::nfs::Named<RowFn>(&::nfs::video::ConvertRow_7f91bd)(lumaRow, chromaRow,
                                                  chromaRow + redAway, out,
                                                  out + rowBytes);
                lumaRow += lumaStride;
                if ((row & 1) != 0) {
                    chromaRow += halfStride;
                }
                out += surfaceStride;
            }
            EndMmx();
            return 0;

        case 2u:
        case 3u:
            ::nfs::Named<SetupFn>(&::nfs::video::Setup_7f9533)(static_cast<int>(mode & 1u));
            for (int row = 0; row < rows; ++row) {
                ::nfs::Named<RowFn>(&::nfs::video::ConvertRow16_7f9227)(lumaRow, chromaRow,
                                                  chromaRow + redAway, out,
                                                  out + rowBytes);
                lumaRow += lumaStride;
                if ((row & 1) != 0) {
                    chromaRow += halfStride;
                }
                FlipWorkingColour();
                out += surfaceStride;
            }
            EndMmx();
            return 0;

        case 4u:
        case 5u:
            ::nfs::Named<SetupFn>(&::nfs::video::Setup_7f9533)(static_cast<int>(mode & 1u));
            for (int row = 0; row < rows; ++row) {
                ::nfs::Named<RowFn>(&::nfs::video::ConvertRowDoubled16_7f92cd)(lumaRow, chromaRow,
                                                  chromaRow + redAway, out,
                                                  out + rowBytes);
                lumaRow += lumaStride;
                if ((row & 1) != 0) {
                    chromaRow += halfStride;
                }
                FlipWorkingColour();
                out += surfaceStride;
            }
            EndMmx();
            return 0;

        default: {
            ::nfs::Named<SetupFn>(&::nfs::video::Setup_7f9533)(static_cast<int>(mode & 1u));

            unsigned char* held = reinterpret_cast<unsigned char*>(NFS_AT(bss_009BDDE8, 0x8));
            unsigned char* spare = reinterpret_cast<unsigned char*>(NFS_AT(bss_009BEE08, 0x8));
            ::nfs::Named<RowFn>(&::nfs::video::ConvertRow_7f91bd)(luma, blue, red, held,
                                              held + rowBytes);

            unsigned char* rowEnd = out + rowBytes;
            for (int row = 0; row < rows; ++row) {
                ::nfs::Named<RowFn>(&::nfs::video::ConvertRow_7f91bd)(lumaRow, chromaRow,
                                                  chromaRow + redAway, spare,
                                                  spare + rowBytes);
                ::nfs::Named<EmitFn>(&::nfs::video::EmitRow16_7f939e)(held, out, rowEnd);
                rowEnd += surfaceStride;
                out += surfaceStride;
                FlipWorkingColour();

                ::nfs::Named<BlendFn>(&::nfs::video::BlendRow16_7f9420)(held, spare, out, rowEnd);
                rowEnd += surfaceStride;
                lumaRow += lumaStride;
                out += surfaceStride;
                FlipWorkingColour();

                if ((row & 1) != 0) {
                    chromaRow += halfStride;
                }
                unsigned char* const was = held;
                held = spare;
                spare = was;
            }
            EndMmx();
            return 0;
        }
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f95c3, nfs::video::BlendPlanesToSurface_7f95c3);
NFS_DIAGNOSTIC_CODE(0x007f95c3, nfs::video::BlendPlanesToSurface_7f95c3);
