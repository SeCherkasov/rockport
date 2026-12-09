#pragma once

#include "core/original.h"

namespace nfs::frontend {

// Borrowed screen whose counter list starts at +0x2c.
struct CareerCounterRows {
    void NFS_THISCALL Rebuild();
};

}  // namespace nfs::frontend
