#pragma once

#include "core/original.h"

namespace nfs::attrib {
char* NFS_THISCALL LocateInPages(void* pageMap, unsigned address, unsigned offset,
                               unsigned flat);
}  // namespace nfs::attrib
