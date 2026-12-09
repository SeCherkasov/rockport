#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::init {

// The executable name and the LANG/FROM strings share one retail record.
// Some network descriptors retain pointers into these same character arrays.
struct BuildLocaleData {
    char releaseName[8];
    char gameAbbreviation[4];
    char executablePrefix[4];
    char languageFinnish[4];
    char languagePolish[4];
    char languageDanish[4];
    char languageSwedish[4];
    char languageDutch[4];
    char languageSpanish[4];
    char languageItalian[4];
    char languageGerman[4];
    char languageFrench[4];
    char languageEnglish[3];
    uint8_t unk_37;
    char languageJapanese[4];
    char languageKorean[4];
    char languageNorthAmerica[4];
    char regionFinnish[4];
    char regionPolish[4];
    char regionDanish[4];
    char regionSwedish[4];
    char regionDutch[4];
    char regionSpanish[4];
    char regionItalian[4];
    char regionGerman[4];
    char regionFrench[4];
    char regionBritish[4];
    char regionUnknown[4];
    char regionKorea[4];
    char regionUs[3];
    uint8_t unk_77;
};
static_assert(sizeof(BuildLocaleData) == 0x78);
static_assert(offsetof(BuildLocaleData, gameAbbreviation) == 0x08);
static_assert(offsetof(BuildLocaleData, executablePrefix) == 0x0c);
static_assert(offsetof(BuildLocaleData, languageEnglish) == 0x34);
static_assert(offsetof(BuildLocaleData, languageNorthAmerica) == 0x40);
static_assert(offsetof(BuildLocaleData, regionFinnish) == 0x44);
static_assert(offsetof(BuildLocaleData, regionUs) == 0x74);

extern const BuildLocaleData buildLocaleData __asm__("buildLocaleData");

inline const BuildLocaleData& BuildLocale() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return buildLocaleData;
#else
    return *reinterpret_cast<const BuildLocaleData*>(0x008a8884u);
#endif
}

}  // namespace nfs::init
