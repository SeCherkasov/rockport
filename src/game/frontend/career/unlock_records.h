#pragma once

namespace nfs::frontend {

inline constexpr unsigned kCareerUnlockCount = 57;

// The career save contains both words, including the bytes the frontend
// does not interpret. Keep the complete row when reading and writing it.
struct alignas(4) CareerUnlockRow {
    unsigned char bytes[8];
};
static_assert(sizeof(CareerUnlockRow) == 8);

using CareerUnlockRows = CareerUnlockRow[kCareerUnlockCount];

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern CareerUnlockRows careerUnlockRows;
#endif

inline CareerUnlockRows& UnlockRows() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return careerUnlockRows;
#else
    return *reinterpret_cast<CareerUnlockRows*>(0x0091cd10u);
#endif
}

}  // namespace nfs::frontend
