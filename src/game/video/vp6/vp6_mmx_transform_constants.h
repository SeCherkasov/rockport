#pragma once

namespace nfs::video {

struct alignas(16) Vp6MmxTransformConstants {
    using Word = unsigned short;
    static constexpr unsigned MaskWordCount = 16;
    static constexpr unsigned MultiplierRows = 7;
    static constexpr unsigned RowWords = 4;
    static constexpr unsigned RoundingWordIndex = MaskWordCount + MultiplierRows * RowWords;

    // The decoder walks these words backward when clearing the masks, then
    // the MMX transforms read fixed groups of four words.
    Word words[RoundingWordIndex + RowWords];
};
static_assert(sizeof(Vp6MmxTransformConstants::Word) == 2);
static_assert(Vp6MmxTransformConstants::MaskWordCount * 2 == 0x20);
static_assert(Vp6MmxTransformConstants::RoundingWordIndex * 2 == 0x58);
static_assert(sizeof(Vp6MmxTransformConstants) == 0x60);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern Vp6MmxTransformConstants vp6MmxTransformConstants;
}
#endif

inline Vp6MmxTransformConstants& MmxTransformConstants() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::vp6MmxTransformConstants;
#else
    return *reinterpret_cast<Vp6MmxTransformConstants*>(0x009c6480u);
#endif
}

}  // namespace nfs::video
