#include "game/frontend/legacy/listdtors.h"
#include "game/memory/runtime_memory.h"

#include "core/hook.h"

namespace nfs::frontend {

template <class List>
void* NFS_THISCALL DeleteHudList(void* storage, unsigned flags) {
    DestroyList<List>(storage);
    if ((flags & 1u) != 0) {
        memory::runtime::Release(storage);
    }
    return storage;
}

template <class List>
void* NFS_THISCALL DeleteHudListFromListener(void* listener, unsigned flags) {
    return DeleteHudList<List>(static_cast<char*>(listener) - detail::kSubobjectOffset, flags);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059cba0, nfs::frontend::DestroyList<nfs::frontend::D_59cba0>);
NFS_DIAGNOSTIC_CODE(0x0059cba0, nfs::frontend::DestroyList<nfs::frontend::D_59cba0>);
NFS_BIND_CODE(0x0059ce30, nfs::frontend::DestroyList<nfs::frontend::D_59ce30>);
NFS_DIAGNOSTIC_CODE(0x0059ce30, nfs::frontend::DestroyList<nfs::frontend::D_59ce30>);
NFS_BIND_CODE(0x0059d030, nfs::frontend::DestroyList<nfs::frontend::D_59d030>);
NFS_DIAGNOSTIC_CODE(0x0059d030, nfs::frontend::DestroyList<nfs::frontend::D_59d030>);
NFS_BIND_CODE(0x0059d210, nfs::frontend::DestroyList<nfs::frontend::D_59d210>);
NFS_DIAGNOSTIC_CODE(0x0059d210, nfs::frontend::DestroyList<nfs::frontend::D_59d210>);
NFS_BIND_CODE(0x0059d3b0, nfs::frontend::DestroyList<nfs::frontend::D_59d3b0>);
NFS_DIAGNOSTIC_CODE(0x0059d3b0, nfs::frontend::DestroyList<nfs::frontend::D_59d3b0>);
NFS_BIND_CODE(0x0059de50, nfs::frontend::DestroyList<nfs::frontend::D_59de50>);
NFS_DIAGNOSTIC_CODE(0x0059de50, nfs::frontend::DestroyList<nfs::frontend::D_59de50>);
NFS_BIND_CODE(0x0059e060, nfs::frontend::DestroyList<nfs::frontend::D_59e060>);
NFS_DIAGNOSTIC_CODE(0x0059e060, nfs::frontend::DestroyList<nfs::frontend::D_59e060>);
NFS_BIND_CODE(0x0059e1d0, nfs::frontend::DestroyList<nfs::frontend::D_59e1d0>);
NFS_DIAGNOSTIC_CODE(0x0059e1d0, nfs::frontend::DestroyList<nfs::frontend::D_59e1d0>);
NFS_BIND_CODE(0x0059e390, nfs::frontend::DestroyList<nfs::frontend::D_59e390>);
NFS_DIAGNOSTIC_CODE(0x0059e390, nfs::frontend::DestroyList<nfs::frontend::D_59e390>);
NFS_BIND_CODE(0x0059e590, nfs::frontend::DestroyList<nfs::frontend::D_59e590>);
NFS_DIAGNOSTIC_CODE(0x0059e590, nfs::frontend::DestroyList<nfs::frontend::D_59e590>);
NFS_BIND_CODE(0x0059e760, nfs::frontend::DestroyList<nfs::frontend::D_59e760>);
NFS_DIAGNOSTIC_CODE(0x0059e760, nfs::frontend::DestroyList<nfs::frontend::D_59e760>);
NFS_BIND_CODE(0x0059ebe0, nfs::frontend::DestroyList<nfs::frontend::D_59ebe0>);
NFS_DIAGNOSTIC_CODE(0x0059ebe0, nfs::frontend::DestroyList<nfs::frontend::D_59ebe0>);
NFS_BIND_CODE(0x0059ed80, nfs::frontend::DestroyList<nfs::frontend::D_59ed80>);
NFS_DIAGNOSTIC_CODE(0x0059ed80, nfs::frontend::DestroyList<nfs::frontend::D_59ed80>);
NFS_BIND_CODE(0x0059ffd0, nfs::frontend::DestroyList<nfs::frontend::D_59ffd0>);
NFS_DIAGNOSTIC_CODE(0x0059ffd0, nfs::frontend::DestroyList<nfs::frontend::D_59ffd0>);
NFS_BIND_CODE(0x005a0140, nfs::frontend::DestroyList<nfs::frontend::D_5a0140>);
NFS_DIAGNOSTIC_CODE(0x005a0140, nfs::frontend::DestroyList<nfs::frontend::D_5a0140>);
NFS_BIND_CODE(0x005a02f0, nfs::frontend::DestroyList<nfs::frontend::D_5a02f0>);
NFS_DIAGNOSTIC_CODE(0x005a02f0, nfs::frontend::DestroyList<nfs::frontend::D_5a02f0>);
NFS_BIND_CODE(0x005a04a0, nfs::frontend::DestroyList<nfs::frontend::D_5a04a0>);
NFS_DIAGNOSTIC_CODE(0x005a04a0, nfs::frontend::DestroyList<nfs::frontend::D_5a04a0>);
NFS_BIND_CODE(0x005a0e60, nfs::frontend::DestroyList<nfs::frontend::D_5a0e60>);
NFS_DIAGNOSTIC_CODE(0x005a0e60, nfs::frontend::DestroyList<nfs::frontend::D_5a0e60>);
NFS_BIND_CODE(0x005a1520, nfs::frontend::DestroyList<nfs::frontend::D_5a1520>);
NFS_DIAGNOSTIC_CODE(0x005a1520, nfs::frontend::DestroyList<nfs::frontend::D_5a1520>);

NFS_BIND_CODE(0x0059cb80, nfs::frontend::DeleteHudList<nfs::frontend::D_59cba0>);
NFS_DIAGNOSTIC_CODE(0x0059cb80, nfs::frontend::DeleteHudList<nfs::frontend::D_59cba0>);
NFS_BIND_CODE(0x0059cb70, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59cba0>);
NFS_DIAGNOSTIC_CODE(0x0059cb70, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59cba0>);
NFS_BIND_CODE(0x0059ce10, nfs::frontend::DeleteHudList<nfs::frontend::D_59ce30>);
NFS_DIAGNOSTIC_CODE(0x0059ce10, nfs::frontend::DeleteHudList<nfs::frontend::D_59ce30>);
NFS_BIND_CODE(0x0059ce00, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59ce30>);
NFS_DIAGNOSTIC_CODE(0x0059ce00, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59ce30>);
NFS_BIND_CODE(0x0059d010, nfs::frontend::DeleteHudList<nfs::frontend::D_59d030>);
NFS_DIAGNOSTIC_CODE(0x0059d010, nfs::frontend::DeleteHudList<nfs::frontend::D_59d030>);
NFS_BIND_CODE(0x0059d000, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59d030>);
NFS_DIAGNOSTIC_CODE(0x0059d000, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59d030>);
NFS_BIND_CODE(0x0059d1f0, nfs::frontend::DeleteHudList<nfs::frontend::D_59d210>);
NFS_DIAGNOSTIC_CODE(0x0059d1f0, nfs::frontend::DeleteHudList<nfs::frontend::D_59d210>);
NFS_BIND_CODE(0x0059d1e0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59d210>);
NFS_DIAGNOSTIC_CODE(0x0059d1e0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59d210>);
NFS_BIND_CODE(0x0059d390, nfs::frontend::DeleteHudList<nfs::frontend::D_59d3b0>);
NFS_DIAGNOSTIC_CODE(0x0059d390, nfs::frontend::DeleteHudList<nfs::frontend::D_59d3b0>);
NFS_BIND_CODE(0x0059d380, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59d3b0>);
NFS_DIAGNOSTIC_CODE(0x0059d380, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59d3b0>);
NFS_BIND_CODE(0x0059de30, nfs::frontend::DeleteHudList<nfs::frontend::D_59de50>);
NFS_DIAGNOSTIC_CODE(0x0059de30, nfs::frontend::DeleteHudList<nfs::frontend::D_59de50>);
NFS_BIND_CODE(0x0059de20, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59de50>);
NFS_DIAGNOSTIC_CODE(0x0059de20, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59de50>);
NFS_BIND_CODE(0x0059e040, nfs::frontend::DeleteHudList<nfs::frontend::D_59e060>);
NFS_DIAGNOSTIC_CODE(0x0059e040, nfs::frontend::DeleteHudList<nfs::frontend::D_59e060>);
NFS_BIND_CODE(0x0059e030, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59e060>);
NFS_DIAGNOSTIC_CODE(0x0059e030, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59e060>);
NFS_BIND_CODE(0x0059e1b0, nfs::frontend::DeleteHudList<nfs::frontend::D_59e1d0>);
NFS_DIAGNOSTIC_CODE(0x0059e1b0, nfs::frontend::DeleteHudList<nfs::frontend::D_59e1d0>);
NFS_BIND_CODE(0x0059e1a0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59e1d0>);
NFS_DIAGNOSTIC_CODE(0x0059e1a0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59e1d0>);
NFS_BIND_CODE(0x0059e370, nfs::frontend::DeleteHudList<nfs::frontend::D_59e390>);
NFS_DIAGNOSTIC_CODE(0x0059e370, nfs::frontend::DeleteHudList<nfs::frontend::D_59e390>);
NFS_BIND_CODE(0x0059e360, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59e390>);
NFS_DIAGNOSTIC_CODE(0x0059e360, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59e390>);
NFS_BIND_CODE(0x0059e570, nfs::frontend::DeleteHudList<nfs::frontend::D_59e590>);
NFS_DIAGNOSTIC_CODE(0x0059e570, nfs::frontend::DeleteHudList<nfs::frontend::D_59e590>);
NFS_BIND_CODE(0x0059e560, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59e590>);
NFS_DIAGNOSTIC_CODE(0x0059e560, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59e590>);
NFS_BIND_CODE(0x0059e740, nfs::frontend::DeleteHudList<nfs::frontend::D_59e760>);
NFS_DIAGNOSTIC_CODE(0x0059e740, nfs::frontend::DeleteHudList<nfs::frontend::D_59e760>);
NFS_BIND_CODE(0x0059e730, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59e760>);
NFS_DIAGNOSTIC_CODE(0x0059e730, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59e760>);
NFS_BIND_CODE(0x0059ebc0, nfs::frontend::DeleteHudList<nfs::frontend::D_59ebe0>);
NFS_DIAGNOSTIC_CODE(0x0059ebc0, nfs::frontend::DeleteHudList<nfs::frontend::D_59ebe0>);
NFS_BIND_CODE(0x0059ebb0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59ebe0>);
NFS_DIAGNOSTIC_CODE(0x0059ebb0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59ebe0>);
NFS_BIND_CODE(0x0059ed60, nfs::frontend::DeleteHudList<nfs::frontend::D_59ed80>);
NFS_DIAGNOSTIC_CODE(0x0059ed60, nfs::frontend::DeleteHudList<nfs::frontend::D_59ed80>);
NFS_BIND_CODE(0x0059ed50, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59ed80>);
NFS_DIAGNOSTIC_CODE(0x0059ed50, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59ed80>);
NFS_BIND_CODE(0x0059ffb0, nfs::frontend::DeleteHudList<nfs::frontend::D_59ffd0>);
NFS_DIAGNOSTIC_CODE(0x0059ffb0, nfs::frontend::DeleteHudList<nfs::frontend::D_59ffd0>);
NFS_BIND_CODE(0x0059ffa0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59ffd0>);
NFS_DIAGNOSTIC_CODE(0x0059ffa0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_59ffd0>);
NFS_BIND_CODE(0x005a0120, nfs::frontend::DeleteHudList<nfs::frontend::D_5a0140>);
NFS_DIAGNOSTIC_CODE(0x005a0120, nfs::frontend::DeleteHudList<nfs::frontend::D_5a0140>);
NFS_BIND_CODE(0x005a0110, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_5a0140>);
NFS_DIAGNOSTIC_CODE(0x005a0110, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_5a0140>);
NFS_BIND_CODE(0x005a02d0, nfs::frontend::DeleteHudList<nfs::frontend::D_5a02f0>);
NFS_DIAGNOSTIC_CODE(0x005a02d0, nfs::frontend::DeleteHudList<nfs::frontend::D_5a02f0>);
NFS_BIND_CODE(0x005a02c0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_5a02f0>);
NFS_DIAGNOSTIC_CODE(0x005a02c0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_5a02f0>);
NFS_BIND_CODE(0x005a0480, nfs::frontend::DeleteHudList<nfs::frontend::D_5a04a0>);
NFS_DIAGNOSTIC_CODE(0x005a0480, nfs::frontend::DeleteHudList<nfs::frontend::D_5a04a0>);
NFS_BIND_CODE(0x005a0470, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_5a04a0>);
NFS_DIAGNOSTIC_CODE(0x005a0470, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_5a04a0>);
NFS_BIND_CODE(0x005a0e40, nfs::frontend::DeleteHudList<nfs::frontend::D_5a0e60>);
NFS_DIAGNOSTIC_CODE(0x005a0e40, nfs::frontend::DeleteHudList<nfs::frontend::D_5a0e60>);
NFS_BIND_CODE(0x005a0e30, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_5a0e60>);
NFS_DIAGNOSTIC_CODE(0x005a0e30, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_5a0e60>);
NFS_BIND_CODE(0x005a1500, nfs::frontend::DeleteHudList<nfs::frontend::D_5a1520>);
NFS_DIAGNOSTIC_CODE(0x005a1500, nfs::frontend::DeleteHudList<nfs::frontend::D_5a1520>);
NFS_BIND_CODE(0x005a14f0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_5a1520>);
NFS_DIAGNOSTIC_CODE(0x005a14f0, nfs::frontend::DeleteHudListFromListener<nfs::frontend::D_5a1520>);
