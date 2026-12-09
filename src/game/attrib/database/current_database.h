#pragma once

namespace nfs::attrib {
struct Database;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern Database* currentDatabase __asm__("currentDatabase");
#endif

inline Database*& CurrentDatabase() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return currentDatabase;
#else
    return *reinterpret_cast<Database**>(0x0090dcbcu);
#endif
}

}  // namespace nfs::attrib
