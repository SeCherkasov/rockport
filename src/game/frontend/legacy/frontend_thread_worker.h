#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// Frontend work item whose Start entry allocates the worker's buffer,
// then passes its address and size to ThreadLauncher.
struct FrontendThreadWorker {
    static unsigned NFS_THISCALL StoreBufferSize(FrontendThreadWorker*, unsigned);
    unsigned field_0;
    unsigned field_4;
    void* field_8;
    unsigned bufferBytes;
    unsigned char pad_10[0x4];
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned char field_24;
    unsigned char pad_25[0x3];
};
static_assert(offsetof(FrontendThreadWorker, field_0) == 0x0);
static_assert(offsetof(FrontendThreadWorker, field_4) == 0x4);
static_assert(offsetof(FrontendThreadWorker, field_8) == 0x8);
static_assert(offsetof(FrontendThreadWorker, bufferBytes) == 0xc);
static_assert(offsetof(FrontendThreadWorker, field_14) == 0x14);
static_assert(offsetof(FrontendThreadWorker, field_18) == 0x18);
static_assert(offsetof(FrontendThreadWorker, field_1c) == 0x1c);
static_assert(offsetof(FrontendThreadWorker, field_20) == 0x20);
static_assert(offsetof(FrontendThreadWorker, field_24) == 0x24);

static_assert(sizeof(FrontendThreadWorker) == 0x28);

}  // namespace nfs::frontend
