#include "game/video/vp6/vp6_frame_decoder.h"
#include <cstdarg>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"




// Bodies of EA library unit 15 that have no file of their own yet.

namespace nfs::sweep53 {
namespace {

template <typename T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

template <typename T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline char* Bytes(void* base, unsigned offset) {
    return static_cast<char*>(base) + offset;
}

}  // namespace
}  // namespace nfs::sweep53

// ---------------------------------------------------------------------------
// The colour-conversion tables of one video mode.
// ---------------------------------------------------------------------------

namespace nfs::sweep53 {
namespace {

// The three doubles the original keeps on the x87 stack across the whole
// function: 1.0 at 0x008942e8, 65536.0 at 0x008c47c0 and 0.5 at 0x008987a8.
// Together they make a rounded 16.16 reciprocal. The call at the end of each
// step is 0x007c4b80, `_ftol`, which is already replaced elsewhere in this
// tree, so the conversion is written as a cast: both truncate toward zero.
inline int Reciprocal(double value) {
    return static_cast<int>((1.0 / value) * 65536.0 + 0.5);
}

}  // namespace

// 0x007fd11d. Fills the six 0x200-byte tables from +0x190 and the two
// 0x100-byte ones from +0x790 out of the mode index at +0. The two long loops
// reload the mode index and recompute the same entry on every step -- the
// original does not hoist it out, and neither does this.
void MakeTables_7fd11d(void* self) {
    const unsigned mode = At<unsigned>(self, 0u);

    int seed = static_cast<int>(*reinterpret_cast<const short*>(
                   ::nfs::OpaqueAt<unsigned char>(NFS_AT(rdata_008C3EB8)) + mode * 2u))
               << 2;
    At<int>(self, 0x190u) = Reciprocal(static_cast<double>(seed));
    At<int>(self, 0x390u) = Global<int>(NFS_AT(rdata_008C41B8) + mode * 4u);
    At<int>(self, 0x590u) = Global<int>(NFS_AT(rdata_008C3FB8) + mode * 4u);

    char* cursor = Bytes(self, 0x394u);
    for (int left = 0x3f; left != 0; --left) {
        const int step = Global<int>(NFS_AT(rdata_008C38B8) + At<unsigned>(self, 0u) * 4u) << 2;
        // The original tests the shifted value and adds 2^32 when it is
        // negative: the fild is signed, the number is not.
        *reinterpret_cast<int*>(cursor - 0x200) =
            Reciprocal(static_cast<double>(static_cast<unsigned>(step)));
        *reinterpret_cast<int*>(cursor) =
            Global<int>(NFS_AT(rdata_008C3CB8) + At<unsigned>(self, 0u) * 4u);
        *reinterpret_cast<int*>(cursor + 0x200) =
            Global<int>(NFS_AT(rdata_008C3AB8) + At<unsigned>(self, 0u) * 4u);
        cursor += 4;
    }

    seed = static_cast<int>(*reinterpret_cast<const short*>(
               ::nfs::OpaqueAt<unsigned char>(NFS_AT(rdata_008C3F38)) + mode * 2u))
           << 2;
    At<int>(self, 0x290u) = Reciprocal(static_cast<double>(seed));
    At<int>(self, 0x490u) = Global<int>(NFS_AT(rdata_008C42B8) + mode * 4u);
    At<int>(self, 0x690u) = Global<int>(NFS_AT(rdata_008C40B8) + mode * 4u);

    cursor = Bytes(self, 0x494u);
    for (int left = 0x3f; left != 0; --left) {
        const int step = Global<int>(NFS_AT(rdata_008C39B8) + At<unsigned>(self, 0u) * 4u) << 2;
        *reinterpret_cast<int*>(cursor - 0x200) =
            Reciprocal(static_cast<double>(static_cast<unsigned>(step)));
        *reinterpret_cast<int*>(cursor) =
            Global<int>(NFS_AT(rdata_008C3DB8) + At<unsigned>(self, 0u) * 4u);
        *reinterpret_cast<int*>(cursor + 0x200) =
            Global<int>(NFS_AT(rdata_008C3BB8) + At<unsigned>(self, 0u) * 4u);
        cursor += 4;
    }

    // Eight copies of the same three words: the source offsets never move,
    // only the destination steps by two bytes.
    short* head = &At<short>(self, 0x18u);
    for (int left = 8; left != 0; --left) {
        head[-8] = At<short>(self, 0x394u);
        head[0] = At<short>(self, 0x194u);
        head[8] = static_cast<short>(At<short>(self, 0x594u) - 1);
        ++head;
    }

    // 7FD2E6 tests the end of the 64 weights, formerly the next object's address.
    const auto* const weights = reinterpret_cast<const unsigned*>(NFS_AT(rdata_008C43B8));
    const unsigned* weight = ::nfs::Opaque(weights);
    const unsigned* const last = ::nfs::Opaque(weights + 64);
    int* slot = &At<int>(self, 0x890u);
    for (; weight < last; ++weight) {
        slot[-0x40] =
            ((Global<int>(NFS_AT(rdata_008C38B8) + At<unsigned>(self, 0u) * 4u) * static_cast<int>(*weight)) << 2) /
            0x64;
        slot[0] =
            ((Global<int>(NFS_AT(rdata_008C39B8) + At<unsigned>(self, 0u) * 4u) * static_cast<int>(*weight)) << 2) /
            0x64;
        ++slot;
    }
}

}  // namespace nfs::sweep53

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007FD2F1, 54 bytes. When the table word +0x3C + 4 * [+0] differs from
// the current one at +0x38, makes +0x4 current and runs the three steps
// 0x007FD03B (one word), 0x007FD11D and 0x007FD063 (two words each, the
// second argument), all cdecl. cdecl, ret.
using StepWith7fd2f1Fn = void(void* state, int value);

void Advance_7fd2f1(unsigned char* state, int value) {
    const unsigned index = At<unsigned>(state, 0);
    if (At<unsigned>(state, 0x3c + index * 4u) == At<unsigned>(state, 0x38)) {
        return;
    }
    At<unsigned>(state, 0x38) = At<unsigned>(state, 0x4);
    Vp6FrameDecoder::BuildQuantizerIndex(reinterpret_cast<Vp6QuantizerState*>(state));
    ::nfs::CodeAt<StepWith7fd2f1Fn>(0x007fd11du)(state, value);
    Vp6FrameDecoder::FillQuantizerScales(reinterpret_cast<Vp6QuantizerState*>(state),
                                          static_cast<unsigned>(value));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fd11d, nfs::sweep53::MakeTables_7fd11d);
NFS_DIAGNOSTIC_CODE(0x007fd11d, nfs::sweep53::MakeTables_7fd11d);
NFS_BIND_CODE(0x007fd2f1, nfs::video::Advance_7fd2f1);
NFS_DIAGNOSTIC_CODE(0x007fd2f1, nfs::video::Advance_7fd2f1);
