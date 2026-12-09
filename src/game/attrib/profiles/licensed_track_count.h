#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {

inline unsigned LicensedTrackCountAddress() {
    return NFS_AT(data_008F42C4);
}

inline int LicensedTrackCountSignedAddress() {
    return NFS_AT_INT(data_008F42C4);
}

}  // namespace nfs::attrib
