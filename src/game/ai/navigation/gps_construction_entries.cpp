#include "game/ai/legacy/gps.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
__attribute__((force_align_arg_pointer))
Gps* NFS_THISCALL GpsConstructEntry(void* storage) {
    return Gps::Construct(storage);
}

__attribute__((force_align_arg_pointer))
void* GpsGuidanceInterfaceEntry() {
    return Gps::GetGuidanceInterface();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0041a5e0, nfs::ai::GpsConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0041a5e0, nfs::ai::GpsConstructEntry);
NFS_BIND_CODE(0x00424380, nfs::ai::GpsGuidanceInterfaceEntry);
NFS_DIAGNOSTIC_CODE(0x00424380, nfs::ai::GpsGuidanceInterfaceEntry);
