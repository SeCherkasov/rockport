#include <string.h>
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006CBB00. The handle at 0x008FB574, or nought where it says none.
unsigned HandleOrZero_6cbb00() {
    const unsigned handle = NFS_OBJ(data_008FB574);
    return handle == 0xffffffffu ? 0u : handle;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006cbb00, nfs::frontend::HandleOrZero_6cbb00);
NFS_DIAGNOSTIC_CODE(0x006cbb00, nfs::frontend::HandleOrZero_6cbb00);
