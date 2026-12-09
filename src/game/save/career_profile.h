#pragma once

#include "core/original.h"

namespace nfs::save {

// These words retain their encoding in the profile; no conversion is applied.
struct SavedCareerPair { unsigned first; unsigned second; };
static_assert(sizeof(SavedCareerPair) == 8);

struct CareerProfileTables {
    static unsigned char* NFS_THISCALL ReadScores(void* context,
        unsigned char* cursor, unsigned char* end);
    static void* NFS_THISCALL ReadPairs(void* context, void* cursor, void* end);
};
}
