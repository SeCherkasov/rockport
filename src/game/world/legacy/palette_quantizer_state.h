#pragma once

namespace nfs::world {

class PaletteQuantizerState {
public:
    enum Word : unsigned { First, Second, Third, Fourth, PaletteIndex };
    static constexpr unsigned kRows = 256;
    static constexpr unsigned kWordsPerRow = 5;

    // Keep one word array: legacy kernels hold an interior channel pointer
    // and traverse to neighbouring channels and rows from that pointer.
    static unsigned Address(Word word = First) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<unsigned>(rows_ + word);
#else
        return 0x009af388u + word * sizeof(int);
#endif
    }

    static unsigned CountAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<unsigned>(&count_);
#else
        return 0x00904a10u;
#endif
    }

    static unsigned* DebtWords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return debt_;
#else
        return reinterpret_cast<unsigned*>(0x009aea70u);
#endif
    }

    static unsigned* CreditWords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return credit_;
#else
        return reinterpret_cast<unsigned*>(0x009aee70u);
#endif
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static int rows_[kRows * kWordsPerRow];
    static int count_;
    static unsigned debt_[kRows];
    static unsigned credit_[kRows];
#endif
};

}  // namespace nfs::world
