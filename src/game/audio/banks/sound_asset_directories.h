#pragma once

#include "core/opaque.h"

namespace nfs::audio {

class SoundAssetDirectories {
public:
    // The native selectors carry one DWORD; keep the low 32-bit address math.
    static const char* Lookup(unsigned folder) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        const unsigned base = reinterpret_cast<unsigned>(paths_);
#else
        const unsigned base = 0x008ee5c0u;
#endif
        const unsigned address = ::nfs::Opaque(base) + folder * sizeof(const char*);
        return *reinterpret_cast<const char* const*>(address);
    }

    static const char* PathfinderPrefix() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return static_cast<const char* volatile&>(paths_[7]);
#else
        return *reinterpret_cast<const char* volatile*>(0x008ee5dcu);
#endif
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static const char* paths_[13];
#endif
};

}  // namespace nfs::audio
