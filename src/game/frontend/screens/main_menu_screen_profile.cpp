#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/package_text.h"
#include "game/text/percent_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/text/game_language.h"
#include "game/frontend/screens/main_menu_screen.h"

#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ClearSubtree(void*);
void MarkSubtree(void*);
void* NFS_STDCALL MeasureCompletion_5a8780(void*);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
}
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }

namespace nfs::frontend {
namespace {
// Borrowed output of 5A8780. The challenge pair is one physical WORD load.
struct CompletionCounts {
    unsigned char game;
    unsigned char career;
    unsigned char rapSheet;
    unsigned char challenges;
    unsigned short challengePair;
    unsigned char unk_6[2];
};
static_assert(sizeof(CompletionCounts) == 8);
static_assert(offsetof(CompletionCounts, challengePair) == 4);
}

void* MainMenuScreen::FindProfileWidget(const char* package, unsigned key) {
    if (package == nullptr) return nullptr;
    void* const screens = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    void* const owner = LookupName(screens, package);
    return owner != nullptr ? FindByMatcher(owner, reinterpret_cast<const void*>(key)) : nullptr;
}

void MainMenuScreen::PublishGroup(unsigned label, bool hidden) {
    const char* const package = static_cast<volatile MainMenuScreen*>(this)->menu.base.packageName;
    const unsigned key = str::HashUpperUnsigned(reinterpret_cast<const char*>(label));
    void* const group = FindProfileWidget(package, key);
    if (hidden) MarkSubtree(group);
    else ClearSubtree(group);
}

void MainMenuScreen::PublishPercent(unsigned label, unsigned count, const char* suffix) {
    const char* const package = static_cast<volatile MainMenuScreen*>(this)->menu.base.packageName;
    const unsigned key = str::HashUpperUnsigned(reinterpret_cast<const char*>(label));
    FormatPackageText(const_cast<char*>(package), key,
        ::nfs::text::IntegerWithSuffixFormat(), count, suffix);
}

void MainMenuScreen::RefreshProfile() {
    void* const database = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    const unsigned char signedIn = static_cast<volatile unsigned char*>(database)[3];
    if (signedIn == 0) {
        PublishGroup(NFS_AT(rdata_0089CE44), true);
        PublishGroup(NFS_AT(rdata_0089CE30), true);
        return;
    }

    CompletionCounts counts;
    MeasureCompletion_5a8780(&counts);
    const auto& liveCounts = static_cast<const volatile CompletionCounts&>(counts);
    const unsigned region = ::nfs::text::GameLanguage::Current();
    const char* const suffix = region == 7 || region == 13 || region == 1 || region == 2 || region == 6
        ? ::nfs::text::SpacedPercentSuffix() : ::nfs::text::PercentSuffix();
    PublishPercent(NFS_AT(rdata_0089CED0), liveCounts.game, suffix);
    PublishPercent(NFS_AT(rdata_0089CEB8), liveCounts.career, suffix);
    PublishGroup(NFS_AT(rdata_0089CEA0), true);
    PublishPercent(NFS_AT(rdata_0089CE88), liveCounts.rapSheet, suffix);

    const unsigned pair = liveCounts.challengePair;
    const char* const challengePackage = static_cast<volatile MainMenuScreen*>(this)->menu.base.packageName;
    const unsigned challengeKey = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089CE68)));
    FormatPackageText(const_cast<char*>(challengePackage), challengeKey,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089CE80)), pair >> 8, pair & 0xffu);
    PublishPercent(NFS_AT(rdata_0089CE50), liveCounts.challenges, suffix);

    void* const freshDatabase = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    void* const profile = *reinterpret_cast<void* volatile*>(
        static_cast<unsigned char*>(freshDatabase) + 0x10);
    const char* const namePackage = static_cast<volatile MainMenuScreen*>(this)->menu.base.packageName;
    const char* const name = attrib::UserProfile::Name(
        reinterpret_cast<const attrib::UserProfile*>(profile));
    FormatPackageText(const_cast<char*>(namePackage), 0xb514e2d8u,
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), name);
    PublishGroup(NFS_AT(rdata_0089CE44), false);
    PublishGroup(NFS_AT(rdata_0089CE30), false);
}
}  // namespace nfs::frontend
