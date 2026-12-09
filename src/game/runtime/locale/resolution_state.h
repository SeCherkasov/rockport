#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::runtime {

using LocaleInfoFunction = int(NFS_STDCALL*)(unsigned long, unsigned long, char*, int);

struct __attribute__((may_alias)) ResolutionState {
    unsigned flags;
    unsigned long language, country;
    int abbreviatedLanguage, abbreviatedCountry;
    const char* countryText;
    int languagePrefix;
    const char* languageText;
    LocaleInfoFunction info;
};
static_assert(offsetof(ResolutionState, language) == 0x04);
static_assert(offsetof(ResolutionState, country) == 0x08);
static_assert(offsetof(ResolutionState, abbreviatedLanguage) == 0x0c);
static_assert(offsetof(ResolutionState, abbreviatedCountry) == 0x10);
static_assert(offsetof(ResolutionState, countryText) == 0x14);
static_assert(offsetof(ResolutionState, languagePrefix) == 0x18);
static_assert(offsetof(ResolutionState, languageText) == 0x1c);
static_assert(offsetof(ResolutionState, info) == 0x20);
static_assert(sizeof(ResolutionState) == 0x24);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern ResolutionState localeNameResolutionState __asm__("localeNameResolutionState");
#endif

inline volatile ResolutionState& LocaleNameResolutionState() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<volatile ResolutionState*>(0x009BAF24u);
#else
    return localeNameResolutionState;
#endif
}

} // namespace nfs::runtime
