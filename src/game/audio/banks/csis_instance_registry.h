#pragma once

#include "core/original.h"

namespace nfs::audio {

int Csis_Class_CreateInstance(unsigned handle, unsigned parameters, void* out);
int Create_831714(void** handle, void* parameters, void** out);
int NFS_THISCALL Guarded_83198b(void* self, void* request);

namespace csis_instances {

// The registrar entry takes three stack words. Its first two words carry
// addresses; preserve its existing entry type for native asm callers.
[[gnu::always_inline]] inline int Create(void* handle, const void* parameters, void* out) {
    const auto handleWord = reinterpret_cast<unsigned>(handle);
    const auto parameterWord = reinterpret_cast<unsigned>(parameters);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return Csis_Class_CreateInstance(handleWord, parameterWord, out);
#else
    return CodeAt<decltype(Csis_Class_CreateInstance)>(0x00831a8au)(
        handleWord, parameterWord, out);
#endif
}

[[gnu::always_inline]] inline int FindForRetry(void* handle, void* request) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return Guarded_83198b(handle, request);
#else
    return CodeAt<decltype(Guarded_83198b)>(0x0083198bu)(handle, request);
#endif
}

// Same creation leaf used by the registrar guard and sound-object sync.
// The caller owns any surrounding lock protocol.
[[gnu::always_inline]] inline int CreateUnlocked(void** handle, void* parameters, void** out) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return Create_831714(handle, parameters, out);
#else
    return CodeAt<decltype(Create_831714)>(0x00831714u)(handle, parameters, out);
#endif
}

}  // namespace csis_instances
}  // namespace nfs::audio
