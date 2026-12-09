#include "game/stl/algorithms/range_rotation.h"
#include "core/hook.h"

namespace nfs::stl {

// Each native address retains its own front; ordinary clients call the owners.
// Element and Rotate are compile-time typed policies, not runtime dispatch.
template <unsigned Identity, class Element,
          unsigned (*Rotate)(Element*, Element*, Element*)>
struct RangeRotationNative {
    static unsigned Apply(Element* first, Element* middle, Element* last)
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls"))) {
        return Rotate(first, middle, last);
    }
};

template <unsigned Identity>
using WordRotationNative = RangeRotationNative<Identity, unsigned, RotateWordRange>;
template <unsigned Identity>
using PairRotationNative = RangeRotationNative<Identity, RotationPair, RotatePairRange>;
template <unsigned Identity>
using BlockRotationNative = RangeRotationNative<Identity, RotationBlock, RotateBlockRange>;

}  // namespace nfs::stl

// Three stack arguments, full raw DWORD reply, caller cleanup.
NFS_BIND_CODE(0x00456960, nfs::stl::PairRotationNative<0x00456960u>::Apply);
NFS_DIAGNOSTIC_CODE(0x00456960, nfs::stl::PairRotationNative<0x00456960u>::Apply);
NFS_BIND_CODE(0x004c9c40, nfs::stl::PairRotationNative<0x004c9c40u>::Apply);
NFS_DIAGNOSTIC_CODE(0x004c9c40, nfs::stl::PairRotationNative<0x004c9c40u>::Apply);
NFS_BIND_CODE(0x005d4f30, nfs::stl::PairRotationNative<0x005d4f30u>::Apply);
NFS_DIAGNOSTIC_CODE(0x005d4f30, nfs::stl::PairRotationNative<0x005d4f30u>::Apply);
NFS_BIND_CODE(0x005d4fb0, nfs::stl::PairRotationNative<0x005d4fb0u>::Apply);
NFS_DIAGNOSTIC_CODE(0x005d4fb0, nfs::stl::PairRotationNative<0x005d4fb0u>::Apply);
NFS_BIND_CODE(0x005eb0a0, nfs::stl::PairRotationNative<0x005eb0a0u>::Apply);
NFS_DIAGNOSTIC_CODE(0x005eb0a0, nfs::stl::PairRotationNative<0x005eb0a0u>::Apply);
NFS_BIND_CODE(0x006ddba0, nfs::stl::PairRotationNative<0x006ddba0u>::Apply);
NFS_DIAGNOSTIC_CODE(0x006ddba0, nfs::stl::PairRotationNative<0x006ddba0u>::Apply);
NFS_BIND_CODE(0x004f2670, nfs::stl::WordRotationNative<0x004f2670u>::Apply);
NFS_DIAGNOSTIC_CODE(0x004f2670, nfs::stl::WordRotationNative<0x004f2670u>::Apply);
NFS_BIND_CODE(0x005eb390, nfs::stl::WordRotationNative<0x005eb390u>::Apply);
NFS_DIAGNOSTIC_CODE(0x005eb390, nfs::stl::WordRotationNative<0x005eb390u>::Apply);
NFS_BIND_CODE(0x0067b300, nfs::stl::WordRotationNative<0x0067b300u>::Apply);
NFS_DIAGNOSTIC_CODE(0x0067b300, nfs::stl::WordRotationNative<0x0067b300u>::Apply);
NFS_BIND_CODE(0x0070c080, nfs::stl::WordRotationNative<0x0070c080u>::Apply);
NFS_DIAGNOSTIC_CODE(0x0070c080, nfs::stl::WordRotationNative<0x0070c080u>::Apply);
NFS_BIND_CODE(0x0070c1d0, nfs::stl::WordRotationNative<0x0070c1d0u>::Apply);
NFS_DIAGNOSTIC_CODE(0x0070c1d0, nfs::stl::WordRotationNative<0x0070c1d0u>::Apply);
NFS_BIND_CODE(0x0072d410, nfs::stl::WordRotationNative<0x0072d410u>::Apply);
NFS_DIAGNOSTIC_CODE(0x0072d410, nfs::stl::WordRotationNative<0x0072d410u>::Apply);
NFS_BIND_CODE(0x0067b190, nfs::stl::BlockRotationNative<0x0067b190u>::Apply);
NFS_DIAGNOSTIC_CODE(0x0067b190, nfs::stl::BlockRotationNative<0x0067b190u>::Apply);
