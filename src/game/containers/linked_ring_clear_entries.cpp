#include "game/containers/linked_list.h"

#include "core/hook.h"

namespace nfs::containers {

template <unsigned Identity>
RingLinks* NFS_THISCALL RingLinks::ClearRuntimeStorage(void* storage) {
    return static_cast<RingLinks*>(storage)->ClearRuntimeNodes();
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x00464d00, nfs::containers::RingLinks::ClearRuntimeStorage<0x00464d00>);
NFS_DIAGNOSTIC_CODE(0x00464d00, nfs::containers::RingLinks::ClearRuntimeStorage<0x00464d00>);
NFS_BIND_CODE(0x0047b610, nfs::containers::RingLinks::ClearRuntimeStorage<0x0047b610>);
NFS_DIAGNOSTIC_CODE(0x0047b610, nfs::containers::RingLinks::ClearRuntimeStorage<0x0047b610>);
NFS_BIND_CODE(0x0047b640, nfs::containers::RingLinks::ClearRuntimeStorage<0x0047b640>);
NFS_DIAGNOSTIC_CODE(0x0047b640, nfs::containers::RingLinks::ClearRuntimeStorage<0x0047b640>);
NFS_BIND_CODE(0x00506520, nfs::containers::RingLinks::ClearRuntimeStorage<0x00506520>);
NFS_DIAGNOSTIC_CODE(0x00506520, nfs::containers::RingLinks::ClearRuntimeStorage<0x00506520>);
NFS_BIND_CODE(0x005080f0, nfs::containers::RingLinks::ClearRuntimeStorage<0x005080f0>);
NFS_DIAGNOSTIC_CODE(0x005080f0, nfs::containers::RingLinks::ClearRuntimeStorage<0x005080f0>);
NFS_BIND_CODE(0x00508120, nfs::containers::RingLinks::ClearRuntimeStorage<0x00508120>);
NFS_DIAGNOSTIC_CODE(0x00508120, nfs::containers::RingLinks::ClearRuntimeStorage<0x00508120>);
NFS_BIND_CODE(0x00527c70, nfs::containers::RingLinks::ClearRuntimeStorage<0x00527c70>);
NFS_DIAGNOSTIC_CODE(0x00527c70, nfs::containers::RingLinks::ClearRuntimeStorage<0x00527c70>);
NFS_BIND_CODE(0x00544b40, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544b40>);
NFS_DIAGNOSTIC_CODE(0x00544b40, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544b40>);
NFS_BIND_CODE(0x00544b70, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544b70>);
NFS_DIAGNOSTIC_CODE(0x00544b70, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544b70>);
NFS_BIND_CODE(0x00544ba0, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544ba0>);
NFS_DIAGNOSTIC_CODE(0x00544ba0, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544ba0>);
NFS_BIND_CODE(0x00544bd0, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544bd0>);
NFS_DIAGNOSTIC_CODE(0x00544bd0, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544bd0>);
NFS_BIND_CODE(0x00544c00, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544c00>);
NFS_DIAGNOSTIC_CODE(0x00544c00, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544c00>);
NFS_BIND_CODE(0x00544c30, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544c30>);
NFS_DIAGNOSTIC_CODE(0x00544c30, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544c30>);
NFS_BIND_CODE(0x00544d60, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544d60>);
NFS_DIAGNOSTIC_CODE(0x00544d60, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544d60>);
NFS_BIND_CODE(0x00544d90, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544d90>);
NFS_DIAGNOSTIC_CODE(0x00544d90, nfs::containers::RingLinks::ClearRuntimeStorage<0x00544d90>);
NFS_BIND_CODE(0x0072cee0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072cee0>);
NFS_DIAGNOSTIC_CODE(0x0072cee0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072cee0>);
NFS_BIND_CODE(0x0072cf10, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072cf10>);
NFS_DIAGNOSTIC_CODE(0x0072cf10, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072cf10>);
NFS_BIND_CODE(0x0072cf40, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072cf40>);
NFS_DIAGNOSTIC_CODE(0x0072cf40, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072cf40>);
NFS_BIND_CODE(0x0072cf90, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072cf90>);
NFS_DIAGNOSTIC_CODE(0x0072cf90, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072cf90>);
NFS_BIND_CODE(0x0072d010, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072d010>);
NFS_DIAGNOSTIC_CODE(0x0072d010, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072d010>);
NFS_BIND_CODE(0x0072e2f0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e2f0>);
NFS_DIAGNOSTIC_CODE(0x0072e2f0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e2f0>);
NFS_BIND_CODE(0x0072e320, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e320>);
NFS_DIAGNOSTIC_CODE(0x0072e320, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e320>);
NFS_BIND_CODE(0x0072e350, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e350>);
NFS_DIAGNOSTIC_CODE(0x0072e350, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e350>);
NFS_BIND_CODE(0x0072e380, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e380>);
NFS_DIAGNOSTIC_CODE(0x0072e380, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e380>);
NFS_BIND_CODE(0x0072e3b0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e3b0>);
NFS_DIAGNOSTIC_CODE(0x0072e3b0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e3b0>);
NFS_BIND_CODE(0x0072e3e0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e3e0>);
NFS_DIAGNOSTIC_CODE(0x0072e3e0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0072e3e0>);
NFS_BIND_CODE(0x0074c5e0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0074c5e0>);
NFS_DIAGNOSTIC_CODE(0x0074c5e0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0074c5e0>);
NFS_BIND_CODE(0x00754440, nfs::containers::RingLinks::ClearRuntimeStorage<0x00754440>);
NFS_DIAGNOSTIC_CODE(0x00754440, nfs::containers::RingLinks::ClearRuntimeStorage<0x00754440>);
NFS_BIND_CODE(0x007545d0, nfs::containers::RingLinks::ClearRuntimeStorage<0x007545d0>);
NFS_DIAGNOSTIC_CODE(0x007545d0, nfs::containers::RingLinks::ClearRuntimeStorage<0x007545d0>);
NFS_BIND_CODE(0x00754600, nfs::containers::RingLinks::ClearRuntimeStorage<0x00754600>);
NFS_DIAGNOSTIC_CODE(0x00754600, nfs::containers::RingLinks::ClearRuntimeStorage<0x00754600>);
NFS_BIND_CODE(0x00754630, nfs::containers::RingLinks::ClearRuntimeStorage<0x00754630>);
NFS_DIAGNOSTIC_CODE(0x00754630, nfs::containers::RingLinks::ClearRuntimeStorage<0x00754630>);
NFS_BIND_CODE(0x00756a60, nfs::containers::RingLinks::ClearRuntimeStorage<0x00756a60>);
NFS_DIAGNOSTIC_CODE(0x00756a60, nfs::containers::RingLinks::ClearRuntimeStorage<0x00756a60>);
NFS_BIND_CODE(0x00758900, nfs::containers::RingLinks::ClearRuntimeStorage<0x00758900>);
NFS_DIAGNOSTIC_CODE(0x00758900, nfs::containers::RingLinks::ClearRuntimeStorage<0x00758900>);
NFS_BIND_CODE(0x00758970, nfs::containers::RingLinks::ClearRuntimeStorage<0x00758970>);
NFS_DIAGNOSTIC_CODE(0x00758970, nfs::containers::RingLinks::ClearRuntimeStorage<0x00758970>);
NFS_BIND_CODE(0x0075a5b0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0075a5b0>);
NFS_DIAGNOSTIC_CODE(0x0075a5b0, nfs::containers::RingLinks::ClearRuntimeStorage<0x0075a5b0>);
NFS_BIND_CODE(0x007925b0, nfs::containers::RingLinks::ClearRuntimeStorage<0x007925b0>);
NFS_DIAGNOSTIC_CODE(0x007925b0, nfs::containers::RingLinks::ClearRuntimeStorage<0x007925b0>);
NFS_BIND_CODE(0x007925e0, nfs::containers::RingLinks::ClearRuntimeStorage<0x007925e0>);
NFS_DIAGNOSTIC_CODE(0x007925e0, nfs::containers::RingLinks::ClearRuntimeStorage<0x007925e0>);
NFS_BIND_CODE(0x00792650, nfs::containers::RingLinks::ClearRuntimeStorage<0x00792650>);
NFS_DIAGNOSTIC_CODE(0x00792650, nfs::containers::RingLinks::ClearRuntimeStorage<0x00792650>);
NFS_BIND_CODE(0x007945a0, nfs::containers::RingLinks::ClearRuntimeStorage<0x007945a0>);
NFS_DIAGNOSTIC_CODE(0x007945a0, nfs::containers::RingLinks::ClearRuntimeStorage<0x007945a0>);
NFS_BIND_CODE(0x007b9d90, nfs::containers::RingLinks::ClearRuntimeStorage<0x007b9d90>);
NFS_DIAGNOSTIC_CODE(0x007b9d90, nfs::containers::RingLinks::ClearRuntimeStorage<0x007b9d90>);
NFS_BIND_CODE(0x007b9dc0, nfs::containers::RingLinks::ClearRuntimeStorage<0x007b9dc0>);
NFS_DIAGNOSTIC_CODE(0x007b9dc0, nfs::containers::RingLinks::ClearRuntimeStorage<0x007b9dc0>);
