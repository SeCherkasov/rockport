#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::save {

struct SaveSearchDefaults {
    const char* pattern;
    std::uint32_t reserved;
};
static_assert(sizeof(SaveSearchDefaults) == 8);
static_assert(offsetof(SaveSearchDefaults, pattern) == 0);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SaveSearchDefaults saveSearchDefaults __asm__("saveSearchDefaults");
#endif

inline const char*& DefaultSaveSearchPatternSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return saveSearchDefaults.pattern;
#else
    return reinterpret_cast<SaveSearchDefaults*>(0x00908240u)->pattern;
#endif
}

}  // namespace nfs::save
