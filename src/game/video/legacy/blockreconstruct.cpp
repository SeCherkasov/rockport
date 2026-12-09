#include "core/hook.h"
#include "core/original.h"
#include "game/video/decoder/mad_workspace.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep53 {
int DecodeBlock_7fb750(void);
}  // namespace nfs::sweep53
namespace nfs::video {
int Step_7fad2d();
void NFS_REGPARM3 FillBlock_7fad4f(void* destination, unsigned, unsigned stride);
void TransformBlock_7fb5b7(void* destination, unsigned stride);
}  // namespace nfs::video



// One macroblock of the intra/motion codec whose block helpers live in
// codecs.cpp: six blocks either decoded afresh or copied from the previous
// picture, then clamped out to the three planes. Called per macroblock by
// 0x007FA6D1.

namespace nfs::video {
namespace {

constexpr unsigned kLumaRowCells = 16;
constexpr unsigned kBlockWidth = 8;
constexpr unsigned kBottomBlockOffset = kBlockWidth * kLumaRowCells;

// Four 8x8 blocks share the 16x16 source plane of the clamp pass.
alignas(16) constinit uint32_t madLumaPlane[kLumaRowCells * kLumaRowCells]{};
static_assert(sizeof(madLumaPlane) == 0x400);

uint32_t* MadLumaPlane() {
    return madLumaPlane;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007FACF0, the shift-register refill: bit count in ecx, no stack words.
using Refill7fb0f9Fn = void NFS_FASTCALL(unsigned count);
// 0x007FAD2D Step_7fad2d (codecs.cpp), cdecl, no words, symbol in eax.
using Step7fb0f9Fn = int();
// 0x007FB750 DecodeBlock_7fb750 (decodeblock.cpp), cdecl, no words; 1
// means the block is flat.
using Decode7fb0f9Fn = int();
// 0x007FAD4F FillBlock_7fad4f (codecs.cpp): eax destination, edx unused,
// ecx stride in cells; caller pops nothing.
using Fill7fb0f9Fn = void NFS_REGPARM3(void* destination, unsigned,
                                       unsigned stride);
// 0x007FB5B7 TransformBlock_7fb5b7 (transformblock.cpp), cdecl, two words.
using Transform7fb0f9Fn = void(void* destination, unsigned stride);
// 0x007FADA4 / 0x007FAE17 ExpandBlock<0x40>/<0x20> (codecs.cpp): eax
// source, edx bias, ecx destination, one stack word the caller pops.
using Expand7fb0f9Fn = void NFS_REGPARM3(const unsigned char* source,
                                         unsigned bias, void* destination,
                                         unsigned sourceStep);
// 0x007FAE8A / 0x007FAFB9 ClampBlock<16>/<8> (codecs.cpp): eax destination,
// edx unused, ecx source, one stack word the caller pops.
using Clamp7fb0f9Fn = void NFS_REGPARM3(void* destination, unsigned,
                                        const void* source,
                                        unsigned destinationStep);

namespace {

// One block: bit clear -- decoded (0x007FB750), then a flat fill
// (0x007FAD4F) when that answers 1 or the transform (0x007FB5B7) when not;
// bit set -- copied from `source` with the bias 2 * symbol - 0x80, through
// `expand`.
inline void Block_7fb0f9(int mask, int bit, void* destination,
                         unsigned cells, unsigned expand,
                         const unsigned char* source, int sourceStep) {
    if ((mask & bit) == 0) {
        if (::nfs::Named<Decode7fb0f9Fn>(&::nfs::sweep53::DecodeBlock_7fb750)() == 1) {
            ::nfs::Named<Fill7fb0f9Fn>(&::nfs::video::FillBlock_7fad4f)(destination, 0u, cells);
        } else {
            ::nfs::Named<Transform7fb0f9Fn>(&::nfs::video::TransformBlock_7fb5b7)(destination, cells);
        }
    } else {
        const int symbol = ::nfs::Named<Step7fb0f9Fn>(&::nfs::video::Step_7fad2d)();
        ::nfs::CodeAt<Expand7fb0f9Fn>(expand)(
            source, static_cast<unsigned>(symbol * 2 - 0x80), destination,
            static_cast<unsigned>(sourceStep));
    }
}

}  // namespace

// 0x007FB0F9, 599 bytes. With the stream flag 0x009C123C clear every block
// is decoded. Otherwise the top two bits of the shift register 0x009C0A30
// pick the mode: 00 -- all six decoded, two bits consumed; 1x -- all six
// copied, one bit consumed (mask 0x3FF); 01 -- the register's top byte
// (0x009C0A33) is the per-block copy mask and eight bits are consumed. Both
// copy modes then read the motion (x, y) as two symbols and move the luma
// source by y * stride + x and the chroma sources by (y >> 1) * (stride >> 1)
// + (x >> 1). Blocks: luma 0x009BFE30, 0x009BFE50, 0x009C0030, 0x009C0050
// (16 cells wide, sources +0, +8, +8 * stride, +8 * stride + 8, bits 1..8),
// chroma 0x009C0330 / 0x009C0430 (8 cells, bits 0x10 / 0x20). Finally the
// three buffers are clamped into the destinations. Cdecl, seven words,
// bare `ret`; 0x007FA6D1 does not read eax.
void ReconstructMacroblock_7fb0f9(const unsigned char* luma,
                                  const unsigned char* blue,
                                  const unsigned char* red, void* lumaOut,
                                  void* blueOut, void* redOut, int stride) {
    const int half = stride >> 1;
    int mask;
    const unsigned char* source = luma;
    if (Global<int>(NFS_AT(bss_009C123C)) == 0) {
        mask = 0;
    } else {
        const unsigned bits = NFS_OBJ(bss_009C0A30, .field_00);
        if ((bits & 0xc0000000u) == 0) {
            mask = 0;
            ::nfs::CodeAt<Refill7fb0f9Fn>(0x007facf0u)(2u);
        } else {
            if (static_cast<int>(bits) < 0) {
                mask = 0x3ff;
                ::nfs::CodeAt<Refill7fb0f9Fn>(0x007facf0u)(1u);
            } else {
                mask = Global<unsigned char>(NFS_AT(bss_009C0A30, 0x3));
                ::nfs::CodeAt<Refill7fb0f9Fn>(0x007facf0u)(8u);
            }
            // 0x007FB157..0x007FB180: the motion.
            const int x = ::nfs::Named<Step7fb0f9Fn>(&::nfs::video::Step_7fad2d)();
            const int y = ::nfs::Named<Step7fb0f9Fn>(&::nfs::video::Step_7fad2d)();
            const int chroma = (y >> 1) * half + (x >> 1);
            blue += chroma;
            source = luma + (y * stride + x);
            red += chroma;
        }
    }

    // 0x007FB183..0x007FB31E: the six blocks.
    auto* const plane = MadLumaPlane();
    auto& workspace = MadBlockWorkspace();
    Block_7fb0f9(mask, 0x1, plane, kLumaRowCells, CodeAddress(0x007fada4u),
                 source, stride);
    Block_7fb0f9(mask, 0x2, plane + kBlockWidth, kLumaRowCells, CodeAddress(0x007fada4u),
                 source + 8, stride);
    Block_7fb0f9(mask, 0x4, plane + kBottomBlockOffset, kLumaRowCells,
                 CodeAddress(0x007fada4u), source + stride * 8, stride);
    Block_7fb0f9(mask, 0x8, plane + kBottomBlockOffset + kBlockWidth, kLumaRowCells,
                 CodeAddress(0x007fada4u), source + stride * 8 + 8, stride);
    Block_7fb0f9(mask, 0x10, workspace.blueChroma,
                 0x8u, CodeAddress(0x007fae17u), blue, half);
    Block_7fb0f9(mask, 0x20, workspace.redChroma,
                 0x8u, CodeAddress(0x007fae17u), red, half);

    // 0x007FB31F..0x007FB344: out to the planes.
    ::nfs::CodeAt<Clamp7fb0f9Fn>(0x007fae8au)(
        lumaOut, 0u, plane, static_cast<unsigned>(stride));
    ::nfs::CodeAt<Clamp7fb0f9Fn>(0x007fafb9u)(
        blueOut, 0u, workspace.blueChroma, static_cast<unsigned>(half));
    ::nfs::CodeAt<Clamp7fb0f9Fn>(0x007fafb9u)(
        redOut, 0u, workspace.redChroma, static_cast<unsigned>(half));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fb0f9, nfs::video::ReconstructMacroblock_7fb0f9);
NFS_DIAGNOSTIC_CODE(0x007fb0f9, nfs::video::ReconstructMacroblock_7fb0f9);
