#pragma once

#include "core/original.h"

namespace nfs::file {

struct StreamEntryPrefix;

class StreamPackRegistry final {
public:
    static StreamEntryPrefix* NFS_THISCALL FindEnabledRecordByKey(
        void* self, unsigned key);
    static int AppendLoadedDataByKeys(
        void* self, const unsigned* keys, int count, unsigned* out, int written);
    static int NFS_THISCALL WaitForName(void* self, const char* name);
    static int WaitForSolidName(const char* name);
    static void* NFS_THISCALL FindByNameThenPromote(void* self, const char* name);
    static void* NFS_THISCALL FindByKeyThenPromote(void* self, unsigned key);
    static int NFS_THISCALL HasRecord(void* self, unsigned key);
    static unsigned NFS_THISCALL EstimateMemory(void* self, const unsigned* keys,
                                                int count, unsigned pool,
                                                unsigned report);
};

}  // namespace nfs::file
