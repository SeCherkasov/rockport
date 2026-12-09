#include "game/video/vp6/vp6_frame_decoder.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep44 {
unsigned ReadBits_80139d(void* self, unsigned count);
unsigned ReadRawField_801332(void* coder, int count);
void InitCoderFromBytes_8012e4(void* self, const unsigned char* buffer);
}  // namespace nfs::sweep44
namespace nfs::video {
int DecodeBit_806f24(void* coder, unsigned probability);
void Refresh_7fd0ef(void* state, unsigned value);
void Store_7fca52(void* self, unsigned value);
void Store_7fca60(void* self, unsigned value);
}  // namespace nfs::video



// 0x0080141B -- the frame header of the On2/VP6 stream: everything read before
// the first block of coefficients, and the sizing that follows from it.
//
// Placement. Three of the bodies this one calls are already restored into
// src/game/video/vp6/vp6.cpp -- 0x007FD022 (nfs::video::CopyTable_7fd022),
// 0x007FCA52 and 0x007FCA60 (nfs::video::Store_7fca52, Store_7fca60) -- and
// none of the three is a hub: each of them belongs to this decoder and nothing
// else calls them. That is three independent witnesses, all naming video, and
// no other subsystem is named at all: the rest of what this body calls
// (0x0080139D, 0x00801332, 0x008012E4, 0x00806F24) still sits in
// unknown/, which is a debt rather than an answer and so casts no vote. The
// caller, 0x008018FE, is not restored.
//
// The object arrives in esi and nothing else arrives at all: no stack word, a
// bare `ret`, and an answer of 0 or 1 in eax. 0x008018FE hands it over as
// `mov esi,...; call`, so the thunk below is what a signature cannot say.
//
// Two readers, and they are not the same thing. The one at +0x4510 is the
// plain bit reader over the container's own bytes, and the header's first few
// fields come out of it. The one at +0x150 is the arithmetic coder, started by
// 0x008012E4 over a byte pointer taken from the reader's cursor -- and the
// offset added to that cursor is the one thing the two frame kinds and the two
// stream layouts really disagree about:
//
//              alternate stream  profile 0     offset
//   key frame        no              no          +2
//   key frame        either          yes         +4
//   inter frame      no              no          +1   (profile not zero)
//   inter frame      otherwise                   +3
//
// and the +4 and +3 cases read a further sixteen bits into +0x4520, which is
// the length of the second stream.
//
// The sizing is four eight-bit numbers out of the coder, each doubled: the
// macroblock counts across and down for the display size and for the coded
// size. Out of them come two fractions -- +0x1C8 over +0x1CC and +0x1D0 over
// +0x1D4 -- which say how the coded picture is stretched onto the displayed
// one, and the original picks them from a fixed ladder of 1/1, 5/4, 5/3 and
// 2/1. The two dimensions the fractions produce are compared against what the
// previous frame produced; when either moved, the plane at +0x264 is wiped --
// luma to 0 and the chroma half above it to 0x80 -- so that nothing of the old
// size survives into the new one.
//
// The quantiser index is read at the very top, six bits, and is not used until
// the very bottom, where it goes to the table object at [+0x13C] together with
// the word its own dequantisation table holds for it.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x0080139D -- ours, nfs::sweep44::ReadBits_80139d: count bits out of the
// plain reader, right-aligned in eax.
unsigned ReadBits(void* reader, unsigned count) {
    return ::nfs::Named<unsigned(void*, unsigned)>(&::nfs::sweep44::ReadBits_80139d)(reader, count);
}

// 0x00801332 -- ours, nfs::sweep44::ReadRawField_801332: count raw bits out of
// the arithmetic coder, most significant first.
unsigned ReadField(void* coder, int count) {
    return ::nfs::Named<unsigned(void*, int)>(&::nfs::sweep44::ReadRawField_801332)(coder, count);
}

// 0x00806F24 -- ours, nfs::video::DecodeBit_806f24.
int DecodeBit(void* coder, unsigned probability) {
    return ::nfs::Named<int(void*, unsigned)>(&::nfs::video::DecodeBit_806f24)(coder, probability);
}

// 0x008012E4 -- ours, nfs::sweep44::InitCoderFromBytes_8012e4.
void StartCoder(void* coder, const unsigned char* source) {
    ::nfs::Named<void(void*, const unsigned char*)>(&::nfs::sweep44::InitCoderFromBytes_8012e4)(coder,
                                                                 source);
}

// 0x007FD022 and 0x007FD0EF both take a second word the original pushes.
// 0x007FD022 is a sixty-four word copy and does not read it; 0x007FD0EF
// hands it on to 0x007FD063 when the table index moved.
using SeedFn = void(void*, unsigned);

// 0x007FCA52 and 0x007FCA60 -- ours: one word each into +0x6C and +0xC0.
using StoreFn = void(void*, unsigned);

// Vp6FrameDecoder re-lays its frame storage after the coded size changes.

// The scale ladder: the numerator and denominator the original writes for each
// of the four rungs, chosen by how far apart the two counts are.
struct Fraction {
    unsigned numerator;
    unsigned denominator;
};

// 0x008015FD and 0x00801662, the same ladder written out twice. It is reached
// only when the coded count is below the shown one, so every rung stretches.
Fraction PickScale(unsigned coded, unsigned shown) {
    if (coded * 5u >= shown * 4u) {
        return Fraction{5u, 4u};
    }
    if (coded * 5u >= shown * 3u) {
        return Fraction{5u, 3u};
    }
    return Fraction{2u, 1u};
}

int ParseFrameHeaderBody(void* self) {
    void* const reader = Bytes(self, 0x4510);
    void* const coder = Bytes(self, 0x150);

    At<unsigned char>(self, 0x1ac) =
        static_cast<unsigned char>(ReadBits(reader, 1));
    const unsigned char quantiser =
        static_cast<unsigned char>(ReadBits(reader, 6));
    const unsigned alternate = ReadBits(reader, 1);
    At<unsigned>(self, 0x948) = alternate;

    if (At<unsigned char>(self, 0x1ac) == 0) {
        At<unsigned char>(self, 0x19c) =
            static_cast<unsigned char>(ReadBits(reader, 5));
        At<unsigned char>(self, 0x19d) =
            static_cast<unsigned char>(ReadBits(reader, 2));

        const unsigned char version = At<unsigned char>(self, 0x19c);
        if (version > 7) {
            return 0;
        }

        // The version goes across as the second word of a call whose target
        // reads only the first. See the note on SeedFn.
        ::nfs::CodeAt<SeedFn>(0x007fd022u)(At<void*>(self, 0x13c), version);

        At<unsigned>(self, 0x1dc) = ReadBits(reader, 1);

        const unsigned char* const cursor = At<const unsigned char*>(reader, 0);
        if (alternate == 0 && At<unsigned char>(self, 0x19d) != 0) {
            StartCoder(coder, cursor + 2);
        } else {
            StartCoder(coder, cursor + 4);
            At<unsigned>(self, 0x4520) = ReadBits(reader, 0x10);
        }

        void* const sub = At<void*>(self, 0x29c);
        ::nfs::Named<StoreFn>(&::nfs::video::Store_7fca52)(sub, At<unsigned>(self, 0x1dc));
        if (At<unsigned>(self, 0x1dc) != 0) {
            ::nfs::Named<StoreFn>(&::nfs::video::Store_7fca60)(At<void*>(self, 0x29c),
                                                At<unsigned>(self, 0x4948));
        }

        // Four counts, each of them doubled as it is read.
        const unsigned codedDown =
            static_cast<unsigned char>(ReadField(coder, 8)) * 2u;
        const unsigned codedAcross =
            static_cast<unsigned char>(ReadField(coder, 8)) * 2u;
        const unsigned shownDown =
            static_cast<unsigned char>(ReadField(coder, 8)) * 2u;
        const unsigned shownAcross =
            static_cast<unsigned char>(ReadField(coder, 8)) * 2u;

        // Both denominators are guarded before either division, because the
        // first frame leaves them at zero.
        if (At<unsigned>(self, 0x1cc) == 0) {
            At<unsigned>(self, 0x1cc) = 1;
        }
        if (At<unsigned>(self, 0x1d4) == 0) {
            At<unsigned>(self, 0x1d4) = 1;
        }

        // What the previous frame's fractions made of the previous size. Both
        // are taken before this frame overwrites the fractions.
        const unsigned wasAcross =
            ((At<unsigned>(self, 0x1f8) * At<unsigned>(self, 0x1c8)) << 3) /
            At<unsigned>(self, 0x1cc);
        const unsigned wasDown =
            ((At<unsigned>(self, 0x1d0) * At<unsigned>(self, 0x1f4)) << 3) /
            At<unsigned>(self, 0x1d4);

        At<unsigned>(self, 0x1e0) = shownAcross << 3;
        At<unsigned>(self, 0x1e4) = shownDown << 3;

        if (codedDown >= shownDown) {
            At<unsigned>(self, 0x1d0) = 1;
            At<unsigned>(self, 0x1d4) = 1;
        } else {
            const Fraction down = PickScale(codedDown, shownDown);
            At<unsigned>(self, 0x1d0) = down.numerator;
            At<unsigned>(self, 0x1d4) = down.denominator;
        }

        if (codedAcross >= shownAcross) {
            At<unsigned>(self, 0x1c8) = 1;
            At<unsigned>(self, 0x1cc) = 1;
        } else {
            const Fraction across = PickScale(codedAcross, shownAcross);
            At<unsigned>(self, 0x1c8) = across.numerator;
            At<unsigned>(self, 0x1cc) = across.denominator;
        }

        const unsigned nowAcross =
            ((At<unsigned>(self, 0x1c8) * codedAcross) << 3) /
            At<unsigned>(self, 0x1cc);
        const unsigned nowDown =
            ((At<unsigned>(self, 0x1d0) * codedDown) << 3) /
            At<unsigned>(self, 0x1d4);
        At<unsigned>(self, 0x234) = nowAcross;
        At<unsigned>(self, 0x238) = nowDown;

        At<unsigned>(self, 0x1d8) = ReadField(coder, 2);

        if (codedDown != At<unsigned>(self, 0x1f4) ||
            codedAcross != At<unsigned>(self, 0x1f8)) {
            At<unsigned>(self, 0x1b0) = codedAcross << 3;
            At<unsigned>(self, 0x1b4) = codedDown << 3;
            Vp6FrameDecoder::ConfigureFrameStorage(static_cast<Vp6FrameStorage*>(self));
        }

        unsigned char* const plane = At<unsigned char*>(self, 0x264);
        const bool moved = wasAcross != nowAcross || wasDown != nowDown;
        if (plane != nullptr && moved) {
            // The two sides carry a border of sixteen on each edge.
            const unsigned span = (At<unsigned>(self, 0x240) + 0x20u) *
                                  (At<unsigned>(self, 0x23c) + 0x20u);
            ::nfs::FillBlock(plane, 0u, span);

            const unsigned again = (At<unsigned>(self, 0x240) + 0x20u) *
                                   (At<unsigned>(self, 0x23c) + 0x20u);
            ::nfs::FillBlock(At<unsigned char*>(self, 0x264) + again,
                             0x80808080u, again >> 1);
        }

        if (At<unsigned char>(self, 0x19d) != 0) {
            if (DecodeBit(coder, 0x80) != 0) {
                At<unsigned char>(self, 0x696) = 2;
                At<unsigned>(self, 0x698) = ReadField(coder, 5) << 5;
                At<unsigned char>(self, 0x697) =
                    static_cast<unsigned char>(ReadField(coder, 3));
            } else {
                At<unsigned char>(self, 0x696) =
                    static_cast<unsigned char>(DecodeBit(coder, 0x80) != 0);
            }
        }
    } else {
        const unsigned char* const cursor = At<const unsigned char*>(reader, 0);
        if (alternate == 0 && At<unsigned char>(self, 0x19d) != 0) {
            StartCoder(coder, cursor + 1);
        } else {
            StartCoder(coder, cursor + 3);
            At<unsigned>(self, 0x4520) = ReadBits(reader, 0x10);
        }

        At<unsigned>(self, 0x69c) =
            static_cast<unsigned>(DecodeBit(coder, 0x80));

        if (At<unsigned char>(self, 0x19d) != 0) {
            const unsigned char first =
                static_cast<unsigned char>(DecodeBit(coder, 0x80));
            At<unsigned char>(self, 0x4538) = first;
            if (first != 0) {
                const unsigned char second =
                    static_cast<unsigned char>(DecodeBit(coder, 0x80));
                At<unsigned char>(self, 0x4538) = static_cast<unsigned char>(
                    second | static_cast<unsigned char>(
                                 At<unsigned char>(self, 0x4538) << 1));
            }
        }
    }

    At<unsigned>(self, 0x4524) =
        static_cast<unsigned>(DecodeBit(coder, 0x80));

    const unsigned index = quantiser;
    At<unsigned>(At<void*>(self, 0x13c), 0) = index;
    void* const tables = At<void*>(self, 0x13c);
    At<unsigned>(tables, 4) = At<unsigned>(tables, 0x3c + index * 4u);

    ::nfs::Named<SeedFn>(&::nfs::video::Refresh_7fd0ef)(At<void*>(self, 0x13c),
                                       At<unsigned char>(self, 0x19c));
    return 1;
}

}  // namespace

NFS_TAKE_ESI_CDECL_R(0, int, ParseFrameHeader_80141b, (), ParseFrameHeaderBody)

}  // namespace nfs::video

NFS_BIND_CODE(0x0080141b, nfs::video::ParseFrameHeader_80141b);
NFS_DIAGNOSTIC_CODE(0x0080141b, nfs::video::ParseFrameHeader_80141b);
