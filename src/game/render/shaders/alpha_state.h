#pragma once

namespace nfs::render {

namespace detail {
inline constexpr unsigned kCachedAlphaWordCount = 5;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned cachedAlphaWords[kCachedAlphaWordCount];
#endif
}  // namespace detail

// Effects consume the five cached alpha words together. Without an effect,
// changes are applied directly to the current device instead.
class AlphaState final {
public:
    static long SetTest(unsigned enable, unsigned reference);
    static long SetBlend(unsigned enable, unsigned source, unsigned destination);
    static long Commit();

    static constexpr unsigned kCachedWordCount = detail::kCachedAlphaWordCount;
    static const unsigned* CachedWords() { return MutableCachedWords(); }
    static void ResetCachedDefaults();

private:
    static unsigned* MutableCachedWords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return detail::cachedAlphaWords;
#else
        return reinterpret_cast<unsigned*>(0x0093de20u);
#endif
    }
    struct TestArguments;
    struct BlendArguments;
    friend struct AlphaStateEntry;
    static long SetTestBorrowed(TestArguments& arguments);
    static long SetBlendBorrowed(BlendArguments& arguments);
};

}  // namespace nfs::render
