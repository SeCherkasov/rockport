#pragma once

namespace nfs::stl {
struct RecordVector;
}

namespace nfs::render {

#if !defined(NFS_ORIGINAL_ADDRESS_CONTRACT)
extern stl::RecordVector secondaryShadowRecords;
#endif

// Both the shadow pass and its exit cleanup use the same vector header.
inline stl::RecordVector& SecondaryShadowRecords() {
#if !defined(NFS_ORIGINAL_ADDRESS_CONTRACT)
    return secondaryShadowRecords;
#else
    return *reinterpret_cast<stl::RecordVector*>(0x00987B54u);
#endif
}

}  // namespace nfs::render
