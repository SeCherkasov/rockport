#pragma once

#include "core/original.h"
#include <cstdint>
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::sim {

struct CinematicDirectorStorage {
    void* director;
    unsigned unk_04;
};
#if !defined(__x86_64__)
static_assert(sizeof(CinematicDirectorStorage) == 8);
#endif
extern CinematicDirectorStorage cinematicDirectorStorage __asm__("cinematicDirectorStorage");
extern float cinematicClockSeconds __asm__("cinematicClockSeconds");

inline std::uintptr_t CinematicDirectorAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(bss_009885C8);
#else
    return reinterpret_cast<std::uintptr_t>(&cinematicDirectorStorage.director);
#endif
}

inline std::uintptr_t CinematicClockAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(bss_009885D8);
#else
    return reinterpret_cast<std::uintptr_t>(&cinematicClockSeconds);
#endif
}

}  // namespace nfs::sim
