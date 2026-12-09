#pragma once

#include <cstdint>

namespace nfs::audio {

class PursuitMusicBankIdentifiers {
public:
    static std::uint32_t Read(std::uint32_t bank) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        // Bank -1 can survive selection. Rebase the native unsigned index
        // into the same image, including the two words before bank zero.
        const volatile std::uint32_t* const words = words_;
        return words[bank + PrefixCount];
#else
        return *reinterpret_cast<const volatile std::uint32_t*>(
            0x008efd20u + bank * sizeof(std::uint32_t));
#endif
    }

private:
    static constexpr std::uint32_t PrefixCount = 2;
    static constexpr std::uint32_t WordCount = PrefixCount + 14;
    static std::uint32_t words_[WordCount];
};

}  // namespace nfs::audio
