#include "core/hook.h"
#include "core/original.h"
#include "game/memory/original_data/objects.h"

namespace nfs::dead {

namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0045EDD0. Three bytes written to three globals standing one after another.
void StoreThreeBytes_45edd0(unsigned char first, unsigned char second,
                            unsigned char third) {
    NFS_OBJ(data_008ED3A4) = first;
    Global<unsigned char>(NFS_AT(data_008ED3A5)) = second;
    Global<unsigned char>(NFS_AT(data_008ED3A5, 0x1)) = third;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x0045edd0, nfs::dead::StoreThreeBytes_45edd0);
NFS_DIAGNOSTIC_CODE(0x0045edd0, nfs::dead::StoreThreeBytes_45edd0);
