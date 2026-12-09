#include "game/text/locale_tags.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/init/build_identity.h"
#include "game/init/build_locale_data.h"
#include "game/text/game_language.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::text {
namespace {
const char* Tag(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
}  // namespace

// Original table for the LANG field. Some language IDs have no tag.
const char* LocaleTags::Language() {
    const unsigned region = init::BuildIdentity::ReadRegion();
    if (region == 0) {
        return init::BuildLocale().languageNorthAmerica;
    }

    if (region == 1 || region == 5 || region == 6 || region == 7 ||
        region == 8 || region == 9) {
        switch (::nfs::text::GameLanguage::Current()) {
            case 0u: return init::BuildLocale().languageEnglish;
            case 1u: return init::BuildLocale().languageFrench;
            case 2u: return init::BuildLocale().languageGerman;
            case 3u: return init::BuildLocale().languageItalian;
            case 4u: return init::BuildLocale().languageSpanish;
            case 5u: return init::BuildLocale().languageDutch;
            case 6u: return init::BuildLocale().languageSwedish;
            case 7u: return init::BuildLocale().languageDanish;
            case 12u: return init::BuildLocale().languagePolish;
            case 13u: return init::BuildLocale().languageFinnish;
            default: return nullptr;
        }
    }

    if (region == 2) {
        return init::BuildLocale().languageKorean;
    }
    if (region == 3) {
        return init::BuildLocale().languageJapanese;
    }
    return init::BuildLocale().languageEnglish;
}

// The FROM field uses the original uppercase region table.
const char* LocaleTags::Region() {
    const unsigned region = init::BuildIdentity::ReadRegion();
    if (region == 0) {
        return init::BuildLocale().regionUs;
    }

    if (region == 1 || region == 5 || region == 6 || region == 7 ||
        region == 8 || region == 9) {
        switch (::nfs::text::GameLanguage::Current()) {
            case 0u: return init::BuildLocale().regionBritish;
            case 1u: return init::BuildLocale().regionFrench;
            case 2u: return init::BuildLocale().regionGerman;
            case 3u: return init::BuildLocale().regionItalian;
            case 4u: return init::BuildLocale().regionSpanish;
            case 5u: return init::BuildLocale().regionDutch;
            case 6u: return init::BuildLocale().regionSwedish;
            case 7u: return init::BuildLocale().regionDanish;
            case 12u: return init::BuildLocale().regionPolish;
            case 13u: return init::BuildLocale().regionFinnish;
            default: return nullptr;
        }
    }

    if (region == 2) {
        return init::BuildLocale().regionKorea;
    }
    if (region == 3) {
        return Tag(NFS_AT(rdata_008A8844, 0x10));
    }
    return init::BuildLocale().regionUnknown;
}

const char* LocaleTags::RegionOverrideOrDefault() {
    char* const text = *reinterpret_cast<char**>(NFS_AT_INT(bss_0091CF90)) + 0x16f;
    if (*text != '\0') {
        return text;
    }
    return Region();
}

}  // namespace nfs::text

NFS_BIND_CODE(0x0064a1e0, nfs::text::LocaleTags::Language);
NFS_DIAGNOSTIC_CODE(0x0064a1e0, nfs::text::LocaleTags::Language);
NFS_BIND_CODE(0x0064baa0, nfs::text::LocaleTags::Language);
NFS_DIAGNOSTIC_CODE(0x0064baa0, nfs::text::LocaleTags::Language);
NFS_BIND_CODE(0x0064a2c0, nfs::text::LocaleTags::Region);
NFS_DIAGNOSTIC_CODE(0x0064a2c0, nfs::text::LocaleTags::Region);
NFS_BIND_CODE(0x0064bab0, nfs::text::LocaleTags::RegionOverrideOrDefault);
NFS_DIAGNOSTIC_CODE(0x0064bab0, nfs::text::LocaleTags::RegionOverrideOrDefault);
