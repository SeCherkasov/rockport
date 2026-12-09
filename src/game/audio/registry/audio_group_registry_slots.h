#pragma once

#include <cstddef>

namespace nfs::audio {

inline constexpr unsigned ResidentBankCount = 4;
using AudioGroupRegistrySlots = void*[ResidentBankCount];

namespace detail {
struct AudioBankRegistryState {
    AudioGroupRegistrySlots residentBanks;
    void* activeBank;
};
static_assert(offsetof(AudioBankRegistryState, activeBank) == 0x10);
static_assert(sizeof(AudioBankRegistryState) == 0x14);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern AudioBankRegistryState audioBankRegistryState;
#endif

inline AudioBankRegistryState& BankRegistryState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return audioBankRegistryState;
#else
    return *reinterpret_cast<AudioBankRegistryState*>(0x009c2954u);
#endif
}
}  // namespace detail

inline AudioGroupRegistrySlots& ResidentBankSlots() {
    return detail::BankRegistryState().residentBanks;
}

inline unsigned ActiveBankAddress() {
    return reinterpret_cast<unsigned>(&detail::BankRegistryState().activeBank);
}

}  // namespace nfs::audio
