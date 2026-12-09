#pragma once

namespace nfs::runtime {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
// The Windows wide-text capability queries share one NUL code unit.
alignas(4) inline constexpr unsigned short kEmptyWideTextProbe[2]{};
static_assert(sizeof(kEmptyWideTextProbe) == 4);
#endif

inline const unsigned short* EmptyWideTextProbe() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return kEmptyWideTextProbe;
#else
    return reinterpret_cast<const unsigned short*>(0x008bd0fcu);
#endif
}

} // namespace nfs::runtime
