#pragma once
#include "core/original.h"

namespace nfs::frontend {
// Resolves the ride's render-record index by its native vehicle name.
unsigned NFS_THISCALL FindCarRenderRecordIndex(void* vehicle);
}
