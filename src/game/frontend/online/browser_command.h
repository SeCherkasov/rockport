#pragma once

namespace nfs::frontend {

inline constexpr int kBrowserCommandCapacity = 0x200;
using BrowserCommandStorage = char[kBrowserCommandCapacity];

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace browser_command_detail {
alignas(32) extern BrowserCommandStorage browserCommand;
}  // namespace browser_command_detail
#endif

// Shared by the command formatter and the offer descriptor it feeds.
inline BrowserCommandStorage& BrowserCommandBuffer() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return browser_command_detail::browserCommand;
#else
    return *reinterpret_cast<BrowserCommandStorage*>(0x009b3ea0u);
#endif
}

}  // namespace nfs::frontend
