#pragma once

#include "core/original.h"

namespace nfs::frontend {

struct CarPartCatalogue {
    static int NFS_THISCALL CountParts(void* catalogue, int model, int slot,
                                       unsigned key, int variant);
    static void* FindWithLevel(int model, int slot, int level);
};

void* NFS_THISCALL CarPartDatabase_NewGetCarPart(
    void* catalogue, int model, int slot, unsigned key, void* cursor,
    int variant);

}  // namespace nfs::frontend
