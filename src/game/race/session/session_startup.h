#pragma once

namespace nfs::race {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace session_startup_detail {
extern int clientCarCount;
extern unsigned serverPeerAddress;
}  // namespace session_startup_detail
#endif

inline int& ClientCarCountSetting() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return session_startup_detail::clientCarCount;
#else
    return *reinterpret_cast<int*>(0x00905d98u);
#endif
}

// IPv4 word read from the SERVERIP startup option.
inline unsigned& ServerPeerAddressSetting() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return session_startup_detail::serverPeerAddress;
#else
    return *reinterpret_cast<unsigned*>(0x009b3e98u);
#endif
}

// Cross-service completion used by the existing session startup transition.
// Stateless workflow; no settings/reporting/session allocation is claimed.
void CompleteSessionStartup() __attribute__((force_align_arg_pointer));

}  // namespace nfs::race
