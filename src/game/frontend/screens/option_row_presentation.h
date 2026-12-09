#pragma once

#include <cstddef>

namespace nfs::frontend {

// Shared observed package prefix for option and leaderboard row presentation.
// Complete screens keep their existing layouts and lifetime owners.
struct __attribute__((may_alias)) OptionRowPresentation {
    unsigned char unk_00[0x10];
    const char* packageName;

    void ClearNamesAndResetStatus();
    void BlankLeaderboardRows(int first, int last);

private:
    void ResetStatus(const char* heldPackage, unsigned statusKey);
};
static_assert(offsetof(OptionRowPresentation, packageName) == 0x10);

}  // namespace nfs::frontend
