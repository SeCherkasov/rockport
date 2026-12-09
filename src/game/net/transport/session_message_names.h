#pragma once

namespace nfs::net {

inline constexpr int kSessionMessageNameCount = 6;
using SessionMessageNameTable = const char*[kSessionMessageNameCount];
static_assert(sizeof(SessionMessageNameTable) == 0x18);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SessionMessageNameTable sessionMessageNameTable __asm__("session_message_names");
#endif

inline const SessionMessageNameTable& SessionMessageNames() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sessionMessageNameTable;
#else
    return *reinterpret_cast<const SessionMessageNameTable*>(0x0090d318u);
#endif
}

}  // namespace nfs::net
