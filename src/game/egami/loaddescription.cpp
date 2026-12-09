#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::egami {
unsigned Measure_7e9bf0(const void* self);
}  // namespace nfs::egami



// LoadDescription, EA library unit 12.

namespace nfs::egami {
void NFS_THISCALL ApplyFlags_7e9ef0(void* self, const void* source);
}  // namespace nfs::egami


// Sweep 53: the CRT-and-media band, 0x007E0000..0x00800000.
//
// What lives here is the tail of the Microsoft runtime the game was linked
// against (string compares, a CRC, the cpuid probe, the decimal formatter that
// printf leans on), the file-cache layer that sits on top of CreateFileA, and
// the video/audio streaming code. The three kinds do not mix, so the file is
// laid out in that order.
//
// Three rules shaped which bodies could be taken at all:
//
//   * A function whose callee expects an argument in a register no C++ calling
//     convention carries is not takeable. MSVC 7.1 did that here more than
//     anywhere else in the image: 0x007edd78 reads its path in eax, 0x007eed65
//     the same, 0x007f0a70 the same, 0x007ed545 takes its object in esi,
//     0x007ed83c an out-parameter in ebx. Every caller of those was dropped;
//     the list is in the batch report.
//   * Fills and copies are written either as a call into the game's own
//     zeroing helpers (0x007f0df9, 0x007f0fe0, 0x007f0e0f) or as inline
//     `rep stos`. A plain C loop turns into memset at -O3 and the original makes
//     no call there.
//   * Every literal address is the one the original names. Where the loop over
//     a fixed-size table would let the compiler fold the base into a run of
//     absolute addresses, the base goes through ::nfs::Opaque first.

namespace nfs::sweep53 {
namespace {

template <typename T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

}  // namespace
}  // namespace nfs::sweep53

// ---------------------------------------------------------------------------
// Texture headers: reading a description into a flag word, and measuring how
// much room a chain of records will take once each is aligned in its own way.
// ---------------------------------------------------------------------------

namespace nfs::egami {
bool IsDepthSupported(unsigned code);
}  // namespace nfs::egami

namespace nfs::sweep53 {

// 0x007ea9a0. Nine booleans of the description are folded into the flag word
// at the head of the target, each one as `(value == 1) ? bit : 0`. MSVC wrote
// that as `setne; dec; and mask; shl 8`: setne gives 1 when the value is not
// one, dec turns that into 0 or -1, and the mask then survives only for the
// value that was one. The shift by eight is why the masks read 0x10000 rather
// than 0x1000000.
//
// 0x007ea930 is ours -- nfs::egami::IsDepthSupported -- so it is called by
// name; an OriginalAt on it would arrive back in this module.
unsigned NFS_THISCALL LoadDescription_7ea9a0(void* self, const void* source) {
    using MeasureFn = unsigned(const void*);

    ::nfs::egami::ApplyFlags_7e9ef0(self, source);

    At<unsigned char>(self, 0u) = At<unsigned char>(const_cast<void*>(source), 0x14u);
    At<unsigned>(self, 0x18u) = At<unsigned short>(const_cast<void*>(source), 0x18u);
    At<unsigned>(self, 0x1cu) = At<unsigned short>(const_cast<void*>(source), 0x1cu);
    At<unsigned>(self, 0x10u) = At<unsigned>(const_cast<void*>(source), 0x20u);
    At<unsigned>(self, 0x14u) = At<unsigned>(const_cast<void*>(source), 0x24u);

    void* const src = const_cast<void*>(source);
    unsigned flags = (At<unsigned>(src, 0x28u) << 28) | (At<unsigned>(self, 0u) & 0xfffffffu);
    At<unsigned>(self, 0u) = flags;

    flags &= 0xfeffffffu;
    flags |= (At<unsigned>(src, 0x30u) == 1u) ? (0x10000u << 8) : 0u;
    At<unsigned>(self, 0u) = flags;

    const bool supported = ::nfs::egami::IsDepthSupported(At<unsigned>(src, 0x14u));
    flags &= 0xffbfffffu;
    if (supported) {
        flags |= (At<unsigned>(src, 0x2cu) == 1u) ? (0x4000u << 8) : 0u;
    }
    At<unsigned>(self, 0u) = flags;

    flags = (flags & 0xfffeffffu) | ((At<unsigned>(src, 0x34u) == 1u) ? (0x100u << 8) : 0u);
    At<unsigned>(self, 0u) = flags;
    flags = (flags & 0xfffdffffu) | ((At<unsigned>(src, 0x38u) == 1u) ? (0x200u << 8) : 0u);
    At<unsigned>(self, 0u) = flags;
    flags = (flags & 0xfffbffffu) | ((At<unsigned>(src, 0x3cu) == 1u) ? (0x400u << 8) : 0u);
    At<unsigned>(self, 0u) = flags;
    flags = (flags & 0xfff7ffffu) | ((At<unsigned>(src, 0x40u) == 1u) ? (0x800u << 8) : 0u);
    At<unsigned>(self, 0u) = flags;
    flags = (flags & 0xffefffffu) | ((At<unsigned>(src, 0x44u) == 1u) ? (0x1000u << 8) : 0u);
    At<unsigned>(self, 0u) = flags;
    flags = (flags & 0xffdfffffu) | ((At<unsigned>(src, 0x48u) == 1u) ? (0x2000u << 8) : 0u);
    At<unsigned>(self, 0u) = flags;
    flags = (flags & 0xff7fffffu) | ((At<unsigned>(src, 0x4cu) == 1u) ? (0x8000u << 8) : 0u);
    At<unsigned>(self, 0u) = flags;

    const unsigned measured = ::nfs::Named<MeasureFn>(&::nfs::egami::Measure_7e9bf0)(source) - 0x20u;

    // The original really does compare self+0x20 against zero and take the
    // other arm when it is; the comparison is written out rather than folded
    // away because that is what the code does.
    const unsigned body = reinterpret_cast<unsigned>(self) + 0x20u;
    if (body == 0u) {
        At<unsigned>(self, 0x8u) = 0u;
        At<unsigned>(self, 0xcu) = 0u;
    } else {
        At<unsigned>(self, 0x8u) = body - reinterpret_cast<unsigned>(self);
        At<unsigned>(self, 0xcu) = measured;
    }
    // eax at the `ret 4` is what 0x007e9bf0 answered less 0x20, on both arms:
    // nothing writes it again after the subtraction.
    return measured;
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007ea9a0, nfs::sweep53::LoadDescription_7ea9a0);
NFS_DIAGNOSTIC_CODE(0x007ea9a0, nfs::sweep53::LoadDescription_7ea9a0);
