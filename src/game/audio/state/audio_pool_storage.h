#pragma once

#include <cstddef>

namespace nfs::audio {

struct AudioPool {
    void* block;
    unsigned unknown04;
    unsigned size;
};

static_assert(offsetof(AudioPool, size) == 8);
static_assert(sizeof(AudioPool) == 12);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern AudioPool audioPool;
inline constexpr AudioPool* kPool = &audioPool;
#else
// The comparison build uses the retail image's own pool.
inline AudioPool* const kPool = reinterpret_cast<AudioPool*>(0x00912840u);
#endif

}  // namespace nfs::audio
