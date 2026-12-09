#pragma once

#include <cstddef>

namespace nfs::render {

// EmitterLibraryHeader, as its methods read it. Offsets are from the bodies
// at 0x004FEE10; the size is not known (no constructor read).
struct EmitterLibraryHeader {
    void* TriggerCells(int index);
    void PrepareRecords();

    unsigned recordsPrepared;
    unsigned char pad_4[0x4];
    int recordCount;
};

static_assert(offsetof(EmitterLibraryHeader, recordsPrepared) == 0x0);
static_assert(offsetof(EmitterLibraryHeader, recordCount) == 0x8);

}  // namespace nfs::render
