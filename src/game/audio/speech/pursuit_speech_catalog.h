#pragma once

#include "game/audio/legacy/csis_handle.h"

#include <cstddef>

namespace nfs::audio::pursuit_speech {

enum class Event : unsigned {
#define PURSUIT_SPEECH_ROW(event, label, registryTag, entryTag, receiver) event,
#include "game/audio/speech/pursuit_speech_catalog.inc"
#undef PURSUIT_SPEECH_ROW
    Count,
};

static_assert(sizeof(CsisLookupDescriptor) == 8);
static_assert(offsetof(CsisLookupDescriptor, registry_tag) == 4);
static_assert(offsetof(CsisLookupDescriptor, entry_tag) == 6);

inline constexpr unsigned kEventCount = static_cast<unsigned>(Event::Count);
static_assert(kEventCount == 139);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(4) extern CsisLookupDescriptor descriptors[kEventCount];
#else
inline constexpr ::nfs::Address kComparisonCatalog = 0x00901BCCu;
#endif

inline const CsisLookupDescriptor* DescriptorFor(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &descriptors[index];
#else
    return reinterpret_cast<const CsisLookupDescriptor*>(
        kComparisonCatalog + index * sizeof(CsisLookupDescriptor));
#endif
}

inline ::nfs::Address DescriptorAddress(Event event) {
    return reinterpret_cast<::nfs::Address>(DescriptorFor(static_cast<unsigned>(event)));
}

template <Event Which>
struct DescriptorLocation {
    static ::nfs::Address Address() { return DescriptorAddress(Which); }
};

}  // namespace nfs::audio::pursuit_speech
