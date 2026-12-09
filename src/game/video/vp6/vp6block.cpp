#include "game/video/decoder/vp6_macroblock_decoder.h"
#include "game/video/vp6/vp6_block_routines.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep44 {
void Present_807915(void* self, int argument);
}  // namespace nfs::sweep44
namespace nfs::video {
unsigned char Decode_8080d7(void* decoder, short* out, int plane);
}  // namespace nfs::video



// One block of a VP6 macroblock, EA library unit 16 -- the step between the
// macroblock decode in decodemacroblock.cpp and the blit (0x00807915).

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

// 0x008080D7 -- coefficient parser of the second token scheme, cdecl, three
// words, the last coefficient index in al.
using Tokens8079c1Fn = unsigned char(void* decoder, short* block, int plane);
// 0x00800A34 ParseBlockCoefficients_800a34 (video/vp6coeff.cpp), cdecl,
// five words, al.
using Coefficients8079c1Fn = unsigned char(void* decoder, short* block,
                                           int plane, void* left,
                                           void* above);
// 0x00808055 PredictComponent_808055 (video/fillrecord.cpp), cdecl, five.
using Predict8079c1Fn = void(void* decoder, int index, void* table,
                             void* first, void* second);
// 0x00807915 Present_807915 (video/fillrecord.cpp), cdecl, two words.
using Present8079c1Fn = void(void* decoder, int index);

// 0x008079C1, 404 bytes. Decodes block `index` (0x80 bytes of coefficients
// at [+0x04] + index * 0x80). The coefficients come from 0x008080D7 when
// +0x4524 is set, else from 0x00800A34 with the two neighbour contexts
// +0xBC/+0xC0; the plane flag is +0x78 != 0. The DC is predicted
// (0x00808055 with +0xC4, +0xBC, +0xC0); the context at [+0xC0] then gets
// the block's reference word from +0x0C + index * 4 at +4, its DC at +0xA
// and the frame-kind word of the table 0x008C4D50 (by +0x08) at +8, each
// copied on into [+0xBC]. The inverse transform is chosen by the last
// coefficient index: up to 1 the DC-only one, which then clears the DC
// word; up to 10 the short one, which then clears exactly the words it
// could have used (0x00807AF5..0x00807B27); above that the full one and all
// 0x20 dwords. Its output is [+0x13C] + 0x180 + 4 * (plane byte of
// 0x008C47B8 by index), its stride +0x274. Then the block is presented
// (0x00807915). The second and third stack words are not read; no caller
// reads eax. Cdecl, bare `ret`.
void Vp6MacroblockDecoder::DecodeBlock(void* decoder, int, int, int index) {
    const unsigned offset = static_cast<unsigned>(index) << 7;
    const int plane = At<int>(decoder, 0x78) != 0 ? 1 : 0;
    unsigned char last;
    if (At<int>(decoder, 0x4524) != 0) {
        last = ::nfs::Named<Tokens8079c1Fn>(&::nfs::video::Decode_8080d7)(
            decoder,
            reinterpret_cast<short*>(At<unsigned char*>(decoder, 0x4) +
                                     offset),
            plane);
    } else {
        last = ::nfs::CodeAt<Coefficients8079c1Fn>(0x00800a34u)(
            decoder,
            reinterpret_cast<short*>(At<unsigned char*>(decoder, 0x4) +
                                     offset),
            plane, At<void*>(decoder, 0xbc), At<void*>(decoder, 0xc0));
    }
    const int count = last;

    // 0x00807A21..0x00807AA9: DC prediction and the two contexts.
    ::nfs::CodeAt<Predict8079c1Fn>(0x00808055u)(
        decoder, index, At<void*>(decoder, 0xc4), At<void*>(decoder, 0xbc),
        At<void*>(decoder, 0xc0));
    At<int>(At<void*>(decoder, 0xc0), 0x4) =
        At<int>(decoder, 0xcu + static_cast<unsigned>(index) * 4u);
    At<int>(At<void*>(decoder, 0xbc), 0x4) =
        At<int>(At<void*>(decoder, 0xc0), 0x4);
    At<short>(At<void*>(decoder, 0xc0), 0xa) =
        At<short>(At<unsigned char*>(decoder, 0x4), offset);
    At<short>(At<void*>(decoder, 0xbc), 0xa) =
        At<short>(At<void*>(decoder, 0xc0), 0xa);
    At<short>(At<void*>(decoder, 0xc0), 0x8) =
        Global<short>(NFS_AT(rdata_008C4D50) + At<unsigned>(decoder, 0x8) * 4u);
    At<short>(At<void*>(decoder, 0xbc), 0x8) =
        At<short>(At<void*>(decoder, 0xc0), 0x8);

    // 0x00807AAD..0x00807B44: the transform by coefficient count.
    const unsigned column =
        Global<unsigned char>(NFS_AT(rdata_008C47B8) + static_cast<unsigned>(index));
    void* const output =
        At<void*>(At<void*>(decoder, 0x13c), 0x180u + column * 4u);
    const int stride = At<int>(decoder, 0x274);
    short* const block = reinterpret_cast<short*>(
        At<unsigned char*>(decoder, 0x4) + offset);
    if (count <= 1) {
        Vp6BlockRoutines::GetInverseTransform(
            Vp6BlockRoutines::InverseTransformSlot::DcOnly)(block, output, stride);
        At<short>(At<unsigned char*>(decoder, 0x4), offset) = 0;
    } else if (count <= 10) {
        Vp6BlockRoutines::GetInverseTransform(
            Vp6BlockRoutines::InverseTransformSlot::FirstTen)(block, output, stride);
        unsigned char* at = At<unsigned char*>(decoder, 0x4) + offset;
        At<unsigned>(at, 0x0) = 0;
        At<unsigned>(at, 0x4) = 0;
        At<unsigned>(at, 0x8) = 0;
        At<unsigned>(at, 0xc) = 0;
        at = At<unsigned char*>(decoder, 0x4) + offset;
        At<unsigned>(at, 0x10) = 0;
        At<unsigned>(at, 0x14) = 0;
        at = At<unsigned char*>(decoder, 0x4) + offset;
        At<unsigned>(at, 0x20) = 0;
        At<unsigned>(at, 0x24) = 0;
        at = At<unsigned char*>(decoder, 0x4) + offset;
        At<unsigned>(at, 0x30) = 0;
        At<unsigned>(at, 0x34) = 0;
        At<short>(At<unsigned char*>(decoder, 0x4), offset + 0x40u) = 0;
    } else {
        Vp6BlockRoutines::GetInverseTransform(
            Vp6BlockRoutines::InverseTransformSlot::Full)(block, output, stride);
        ::nfs::FillWords(At<unsigned char*>(decoder, 0x4) + offset, 0u,
                         0x20u);
    }
    ::nfs::Named<Present8079c1Fn>(&::nfs::sweep44::Present_807915)(decoder, index);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008079c1, nfs::video::Vp6MacroblockDecoder::DecodeBlock);
NFS_DIAGNOSTIC_CODE(0x008079c1, nfs::video::Vp6MacroblockDecoder::DecodeBlock);
