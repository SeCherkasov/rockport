#pragma once

namespace nfs::frontend {

// Shared byte used by the menu, availability checks and replay. Some checks
// OR the whole byte into their answer, so keep the value as a byte.
class ContentAvailabilityOverride final {
public:
    static unsigned char& Byte() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return byte_;
#else
        return *reinterpret_cast<unsigned char*>(0x00926124u);
#endif
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static unsigned char byte_;
#endif
};

}  // namespace nfs::frontend
