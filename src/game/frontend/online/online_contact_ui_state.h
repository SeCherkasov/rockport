#pragma once

#include <cstddef>

namespace nfs::frontend {

struct OnlineContactUiState {
    // 0: none, 1: sent invitation, 2: received invitation, 3: name entry.
    static inline int& InvitationMode();
    // Network notifications and dialog actions request a refresh of the list.
    static inline unsigned& RefreshPending();
};

namespace detail {
struct OnlineContactRefreshStorage {
    unsigned pending;
    unsigned char unk_04[4];
};
static_assert(sizeof(int) == 4);
static_assert(sizeof(OnlineContactRefreshStorage) == 8);
static_assert(offsetof(OnlineContactRefreshStorage, pending) == 0);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern int onlineContactInvitationMode __asm__("onlineContactInvitationMode");
extern OnlineContactRefreshStorage onlineContactRefreshStorage
    __asm__("onlineContactRefreshStorage");
#endif
}  // namespace detail

inline int& OnlineContactUiState::InvitationMode() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::onlineContactInvitationMode;
#else
    return *reinterpret_cast<int*>(0x0091ca8cu);
#endif
}

inline unsigned& OnlineContactUiState::RefreshPending() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::onlineContactRefreshStorage.pending;
#else
    return reinterpret_cast<detail::OnlineContactRefreshStorage*>(0x0091ca90u)->pending;
#endif
}

}  // namespace nfs::frontend
