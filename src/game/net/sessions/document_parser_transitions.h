#pragma once

#include <cstdint>

namespace nfs::net {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const std::uint32_t documentParserTransitions[6]
    __asm__("documentParserTransitions");
#endif

[[gnu::always_inline]] inline const signed char* DocumentParserTransitions() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const signed char*>(documentParserTransitions);
#else
    return reinterpret_cast<const signed char*>(0x008c623cu);
#endif
}

}  // namespace nfs::net
