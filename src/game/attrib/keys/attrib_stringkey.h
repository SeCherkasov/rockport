#pragma once

#include <cstddef>

namespace nfs::attrib {

// The observed StringKey prefix; no storage beyond its text pointer is inferred.
struct __attribute__((may_alias)) StringKey {
    unsigned hashLow;
    unsigned hashHigh;
    unsigned hash;
    const char* text;

    StringKey* Initialize(const char* value);
    unsigned InitializeStringHashes(const char* value);

    static unsigned InitializeDriveActionKeysA();
    static unsigned InitializeDriveActionKeysB();
};
static_assert(offsetof(StringKey, hashLow) == 0x0);
static_assert(offsetof(StringKey, hashHigh) == 0x4);
static_assert(offsetof(StringKey, hash) == 0x8);
static_assert(offsetof(StringKey, text) == 0xc);

}  // namespace nfs::attrib
