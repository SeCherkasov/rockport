#pragma once

#include "core/original.h"

namespace nfs::frontend {

// Borrowed career counter bank at profile+0x90e0. No image size is implied.
struct CareerCounters {
    void NFS_THISCALL Read(unsigned which, int* count, int* worth);
};

}  // namespace nfs::frontend
