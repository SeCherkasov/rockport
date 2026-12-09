#pragma once

namespace nfs::anim {

inline constexpr int kCameraMomentRecordCount = 21;

struct CameraMomentRecord {
    char name[0x1c];
};
static_assert(sizeof(CameraMomentRecord) == 0x1c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const CameraMomentRecord cameraMomentRecords[kCameraMomentRecordCount];
#endif

inline const CameraMomentRecord* FindCameraMomentRecord(int index) {
    if (index < 0 || index >= kCameraMomentRecordCount) return nullptr;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &cameraMomentRecords[index];
#else
    return reinterpret_cast<const CameraMomentRecord*>(0x008930b0u) + index;
#endif
}

}  // namespace nfs::anim
