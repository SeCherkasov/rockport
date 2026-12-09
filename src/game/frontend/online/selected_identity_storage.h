#pragma once

#include "core/original.h"

namespace nfs::frontend {

// Borrow the active identity field from the supplied storage.
char* NFS_THISCALL SelectedIdentityStorage(void* storage);

}  // namespace nfs::frontend
