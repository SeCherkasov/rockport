#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::video {

// The MAD decoder builds 64 scale words (DC first), then uses two 8x8
// chroma work planes for reconstruction. Stock 0x007FB8CF addresses the
// entire scale table by a byte offset from its DC word.
struct alignas(16) MadWorkspace {
    static constexpr unsigned CoefficientCount = 64;
    static constexpr unsigned ChromaBlockCells = 8 * 8;

    std::int32_t coefficientScales[CoefficientCount];
    std::uint32_t blueChroma[ChromaBlockCells];
    std::uint32_t redChroma[ChromaBlockCells];
};

static_assert(offsetof(MadWorkspace, coefficientScales) == 0);
static_assert(offsetof(MadWorkspace, coefficientScales[1]) == 4);
static_assert(offsetof(MadWorkspace, blueChroma) == 0x100);
static_assert(offsetof(MadWorkspace, redChroma) == 0x200);
static_assert(sizeof(MadWorkspace) == 0x300);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern MadWorkspace madWorkspace;
}
#endif

inline MadWorkspace& MadBlockWorkspace() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::madWorkspace;
#else
    return *reinterpret_cast<MadWorkspace*>(0x009C0230u);
#endif
}

}  // namespace nfs::video
