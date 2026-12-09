#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input::diagnostic_text {

inline const char* DirectInputCreationFailed() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_008AFB80));
}

}  // namespace nfs::input::diagnostic_text
