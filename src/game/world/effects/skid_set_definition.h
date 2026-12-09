#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern NFS_COPY_READONLY Rdata_008B2A08 skidSegmentEncodingAndPoolName __asm__("skidSegmentEncodingAndPoolName");

namespace raw {
extern unsigned char skidSegmentEncodingAndPoolName[] __asm__("skidSegmentEncodingAndPoolName");
}

namespace at {
inline constexpr unsigned skidSegmentEncodingAndPoolName = 0x008B2A08u;
}

}  // namespace nfs::copy
