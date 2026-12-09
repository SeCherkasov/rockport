#include "game/containers/pair_array.h"
#include "core/hook.h"

namespace nfs::array::pairs {
void NFS_THISCALL PairReserve(PairVec* self, unsigned capacity) {
    self->Reserve(capacity);
}
}  // namespace nfs::array::pairs

NFS_BIND_CODE(0x0041c080, nfs::array::pairs::PairReserve);
NFS_DIAGNOSTIC_CODE(0x0041c080, nfs::array::pairs::PairReserve);
NFS_BIND_CODE(0x004c01d0, nfs::array::pairs::PairReserve);
NFS_DIAGNOSTIC_CODE(0x004c01d0, nfs::array::pairs::PairReserve);
NFS_BIND_CODE(0x004eab00, nfs::array::pairs::PairReserve);
NFS_DIAGNOSTIC_CODE(0x004eab00, nfs::array::pairs::PairReserve);
NFS_BIND_CODE(0x004ead20, nfs::array::pairs::PairReserve);
NFS_DIAGNOSTIC_CODE(0x004ead20, nfs::array::pairs::PairReserve);
