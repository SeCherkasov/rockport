#pragma once

#include <cstddef>

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio::resource_names {

inline const char* PartUpdate() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_00896E78));
}

inline const char* Initialize() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_00898858, offsetof(::nfs::copy::Rdata_00898858, field_04)));
}

inline const char* MainMixMap() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089906C, offsetof(::nfs::copy::Rdata_0089906C, field_04)));
}

inline const char* PlayStart() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_008B264C));
}

}  // namespace nfs::audio::resource_names
