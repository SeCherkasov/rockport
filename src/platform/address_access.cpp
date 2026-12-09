#include "platform/address_access.h"
#include "platform/imports.h"

#include "core/original.h"

namespace nfs::platform {

int CanReadAddressRange(const void* pointer, unsigned bytes) {
    using IsBadReadPtr = int NFS_STDCALL(const void*, unsigned);
    auto* const check = *reinterpret_cast<IsBadReadPtr**>(NFS_IMPORT_AT(IsBadReadPtr));
    return check(pointer, bytes) == 0;
}

int CanWriteAddressRange(void* pointer, unsigned bytes) {
    using IsBadWritePtr = int NFS_STDCALL(void*, unsigned);
    auto* const check = *reinterpret_cast<IsBadWritePtr**>(NFS_IMPORT_AT(IsBadWritePtr));
    return check(pointer, bytes) == 0;
}

}  // namespace nfs::platform
