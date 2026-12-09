#pragma once

namespace nfs::video {

struct Vp6FilterCoefficientCatalog {
    enum class QualityBand : unsigned { Low, Medium, High };
    enum class PostFilterMode : unsigned { Mode2, Mode5 };

    static constexpr unsigned QuantiserCount = 64;
    static constexpr unsigned PhaseCount = 8;
    static constexpr unsigned QualityCount = 3;

    static constexpr unsigned FourTapOffset = 10;
    static constexpr unsigned TwoTapOffset = FourTapOffset + 4 * PhaseCount;
    static constexpr unsigned CompanionOffset = TwoTapOffset + 2 * PhaseCount;
    static constexpr unsigned MaskedOffset = CompanionOffset + QualityCount * QuantiserCount;
    static constexpr unsigned EdgeOffset = MaskedOffset + QuantiserCount;
    static constexpr unsigned PostOffset = EdgeOffset + QualityCount * QuantiserCount;
    static constexpr unsigned FloorOffset = PostOffset + 2 * QuantiserCount;

    // Keep one signed word array: native readers index each named slice without
    // clamping; no independent array boundaries are inserted between slices.
    int words[FloorOffset + QuantiserCount];

    const int* MotionPredictionModes() const { return words; }
    const int* FourTapPhases() const { return words + FourTapOffset; }
    const int* TwoTapPhases() const { return words + TwoTapOffset; }
    const int* CompanionEdgeLimits(QualityBand band) const {
        return words + CompanionOffset + static_cast<unsigned>(band) * QuantiserCount;
    }
    const int* MaskedEdgeLimits() const { return words + MaskedOffset; }
    const int* EdgeLimits(QualityBand band) const {
        return words + EdgeOffset + static_cast<unsigned>(band) * QuantiserCount;
    }
    const int* PostFilterStrengths(PostFilterMode mode) const {
        return words + PostOffset + static_cast<unsigned>(mode) * QuantiserCount;
    }
    int ReadSmoothingFloor(int quantiser) const {
        const volatile int* floors = words + FloorOffset;
        return floors[quantiser];
    }
};
static_assert(sizeof(int) == 4);
static_assert(Vp6FilterCoefficientCatalog::FourTapOffset * 4 == 0x28);
static_assert(Vp6FilterCoefficientCatalog::TwoTapOffset * 4 == 0xa8);
static_assert(Vp6FilterCoefficientCatalog::CompanionOffset * 4 == 0xe8);
static_assert(Vp6FilterCoefficientCatalog::MaskedOffset * 4 == 0x3e8);
static_assert(Vp6FilterCoefficientCatalog::EdgeOffset * 4 == 0x4e8);
static_assert(Vp6FilterCoefficientCatalog::PostOffset * 4 == 0x7e8);
static_assert(Vp6FilterCoefficientCatalog::FloorOffset * 4 == 0x9e8);
static_assert(sizeof(Vp6FilterCoefficientCatalog) == 0xae8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
alignas(16) extern const Vp6FilterCoefficientCatalog vp6FilterCoefficientCatalog;
}
#endif

inline const Vp6FilterCoefficientCatalog& FilterCoefficientCatalog() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::vp6FilterCoefficientCatalog;
#else
    return *reinterpret_cast<const Vp6FilterCoefficientCatalog*>(0x0090a2d0u);
#endif
}

}  // namespace nfs::video
