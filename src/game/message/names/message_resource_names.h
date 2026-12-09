#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message::resource_names {

inline const char* SmsMailboxesPackage() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089F1C0));
}

}  // namespace nfs::message::resource_names
