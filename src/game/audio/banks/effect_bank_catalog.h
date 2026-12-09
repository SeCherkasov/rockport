#pragma once

#include <cstddef>

namespace nfs::audio {

inline constexpr std::size_t effectBankCount = 12;
using EffectBankNameArray = const char*[effectBankCount];
static_assert(sizeof(EffectBankNameArray) == 0x30);

extern EffectBankNameArray effectBankNames __asm__("effectBankNames");

inline const EffectBankNameArray& EffectBankNames() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return effectBankNames;
#else
    return *reinterpret_cast<const EffectBankNameArray*>(0x008efcc0u);
#endif
}

}  // namespace nfs::audio
