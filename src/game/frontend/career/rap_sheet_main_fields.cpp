#include "core/original_data/shared/text_tokens.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/race/database/race_bin.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/career/rap_sheet_main_detail.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/engine/fengine.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "core/fill.h"

namespace nfs::frontend {
using namespace rap_sheet_detail;
namespace {
void* FindWidget(const char* name, unsigned key) {
    if (name == nullptr) return nullptr;
    void* const owner = LookupName(Engine(), name);
    return owner != nullptr ? FindByMatcher(owner, Key(key)) : nullptr;
}
// The one lookup inlined at 52F213 uses the same accepted package owners.
void* FindChallengeOwner(const char* name) {
    if (name == nullptr) return nullptr;
    void* const wrapper = Engine();
    if (TextLength(name) == 0) return nullptr;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0)
        return FEPackageManager::Current()->FindPackage(name);
    auto* const activeEngine = static_cast<FEngine*>(At<void*>(Engine(), 0));
    void* const package = activeEngine->activePackages.FindByName(name);
    if (package != nullptr) return package;
    // 52F261 dereferences the original wrapper after the active lookup.
    auto* const idleEngine = static_cast<FEngine*>(At<void*>(wrapper, 0));
    return idleEngine->FindIdlePackage(name);
}
void RaiseAndMark(void* widget) {
    if (widget == nullptr) return;
    const unsigned flags = At<unsigned>(widget, 0x1c);
    const int kind = At<int>(widget, 0x18);
    At<unsigned>(widget, 0x1c) = flags | 0x02400001u;
    if (kind != 5) return;
    void* child = At<void*>(widget, 0x64);
    int remaining = At<int>(widget, 0x60);
    while (remaining > 0) {
        MarkSubtree(child);
        child = At<void*>(child, 4);
        --remaining;
    }
}
void LowerAndClear(void* widget) {
    if (widget == nullptr) return;
    const unsigned flags = At<unsigned>(widget, 0x1c);
    if ((flags & 0x40u) != 0) return;
    At<unsigned>(widget, 0x1c) = (flags & ~1u) | 0x02400000u;
    if (At<int>(widget, 0x18) != 5) return;
    void* child = At<void*>(widget, 0x64);
    int remaining = At<int>(widget, 0x60);
    while (remaining > 0) {
        ClearSubtree(child);
        child = At<void*>(child, 4);
        --remaining;
    }
}
// Immediate attribute boundaries retain their observed ECX/RET4 contracts.
unsigned RaceTarget(void* record) {
    return CodeAt<unsigned NFS_THISCALL(void*)>(0x005dd1a0u)(record);
}
unsigned MarkerTarget(void* record) {
    return CodeAt<unsigned NFS_THISCALL(void*)>(0x005dd180u)(record);
}
unsigned BountyTarget(void* record) {
    return CodeAt<unsigned NFS_THISCALL(void*)>(0x005dd160u)(record);
}
void* ChallengeValue(void* record, unsigned index) {
    return CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x00601020u)(record, index);
}
unsigned ComparisonChild(unsigned actual, unsigned target) {
    return __builtin_bit_cast(int, actual) >= __builtin_bit_cast(int, target)
        ? 0xe6361f46u : 0x0016a259u;
}
}
void rap_sheet_detail::SelectAndClear(const char* name, unsigned collection, unsigned child) {
    void* const widget = FindWidget(name, collection);
    if (widget == nullptr) return;
    void* const item = static_cast<::nfs::frontend::FEObject*>(widget)->FindScript(Key(child));
    if (item == nullptr) return;
    static_cast<::nfs::frontend::FEObject*>(widget)->MakeScriptCurrent(item, 0);
    At<unsigned>(item, 0x10) = 0;
}
void RapSheetMainScreen::PublishIdentity() {
    char line[0x20];
    const unsigned formatKey = Fields(this).inRace != 0 ? 0x96ca2471u : 0x3a64de21u;
    // Native holds the index across the localization callback (52F0D4/F2).
    const unsigned index = RivalIndex();
    const char* const format = Localized(formatKey);
    str::FormatIgnoringSize(line, 0x20, format, index);
    Publish(Package(this), 0x242657ceu, Text(NFS_AT(singleStringFormat)), line);
    const unsigned aliasKey = str::HashFormatted(Text(NFS_AT(rdata_0089D748)), RivalIndex());
    const char* const alias = Localized(aliasKey);
    const unsigned challengeKey = str::HashFormatted(Text(NFS_AT(rdata_0089D728)), RivalIndex());
    const char* const challenge = Localized(challengeKey);
    Publish(Package(this), 0x7ac3d0c9u, Text(NFS_AT(singleStringFormat)), alias);
    Publish(Package(this), 0x79cf0442u, Text(NFS_AT(singleStringFormat)), challenge);
}
void RapSheetMainScreen::RefreshChallenge(void* record) {
    auto& fields = Fields(this);
    const unsigned count = attrib::ValueCount<0xd5a174aau>(
        static_cast<attrib::CollectionHandle*>(record));
    fields.challengeAvailable = 0;
    for (unsigned index = 0; index < count; ++index) {
        void* const value = ChallengeValue(record, index);
        auto* const database = static_cast<race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()));
        void* const entry = database->FindByEventHash(__builtin_bit_cast(unsigned, value));
        const unsigned char state = static_cast<unsigned char>(race::RaceParameters::IsAvailable(entry, 2));
        fields.challengeAvailable = static_cast<unsigned char>(fields.challengeAvailable | state);
    }
    fields.challengeLocked = 0;
    void* const profile = Profile();
    if ((At<unsigned>(profile, 0xac) & (1u << 14)) != 0 ||
        __builtin_bit_cast(int, static_cast<unsigned>(RivalIndex())) >
            static_cast<int>(At<unsigned char>(profile, 0xb0)))
        fields.challengeLocked = 1;

    void* const owner = FindChallengeOwner(Package(this));
    RaiseAndMark(owner != nullptr ? FindByMatcher(owner, Key(0x34d4433bu)) : nullptr);
    if (fields.challengeLocked != 0) {
        RaiseAndMark(Widget(0x55f6aa1au));
        LowerAndClear(Widget(0x34d4433bu));
        const char* const package = Package(this);
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(Engine()), 0xb4c144b1u, package, -4, 0xff);
    } else if (fields.challengeAvailable != 0) {
        const unsigned key = str::HashFormatted(Text(NFS_AT(rdata_0089D70C)));
        const char* const package = Package(this);
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(Engine()), reinterpret_cast<void*>(key), package,
            -4, 0xff);
        LowerAndClear(Widget(0x55f6aa1au));
    } else {
        const unsigned key = str::HashFormatted(Text(NFS_AT(rdata_0089D6F0)));
        const char* const package = Package(this);
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(Engine()), reinterpret_cast<void*>(key), package,
            -4, 0xff);
        MarkSubtree(Widget(0x55f6aa1au));
    }
}
void RapSheetMainScreen::PublishCareerTotals() {
    const char* package = Package(this);
    const unsigned total = __builtin_bit_cast(unsigned,
        ::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(static_cast<unsigned char*>(Profile()) + 0x414)));
    const char* text = Localized(0xce6b99b1u);
    FormatPackageText(const_cast<char*>(package), 0xb514e2d8u,
        Text(NFS_AT(rdata_0089D6E8)), text, total);
    const unsigned bound = At<unsigned>(Profile(), 0xb4);
    package = Package(this);
    text = Localized(0x073b79e0u);
    FormatPackageText(const_cast<char*>(package), 0xf91a59f6u,
        Text(NFS_AT(rdata_0089D6E8)), text, bound);
}
void RapSheetMainScreen::RefreshRival() {
    auto* const database = static_cast<const race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()));
    race::RaceBin* const record = database->FindBin(RivalIndex());
    const unsigned races = race::GetAwardedRaceWins(record);
    const unsigned raceTarget = RaceTarget(record);
    const unsigned markers = race::GetCompletedChallenges(record);
    const unsigned markerTarget = MarkerTarget(record);
    const unsigned bounty = __builtin_bit_cast(unsigned,
        ::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(static_cast<unsigned char*>(Profile()) + 0x414)));
    const unsigned bountyTarget = BountyTarget(record);
    const char* const numberFormat = Text(NFS_AT(rdata_0089D748, 0x1c));
    const char* const moneyFormat = Text(NFS_AT(rdata_0089C2BC, 0x14));
    Publish(Package(this), 0x15d80973u, numberFormat, races);
    Publish(Package(this), 0xd802fba8u, numberFormat, markers);
    Publish(Package(this), 0x322b18f9u, moneyFormat, bounty);
    Publish(Package(this), 0xde7ad199u, numberFormat, raceTarget);
    Publish(Package(this), 0x7242962eu, numberFormat, markerTarget);
    Publish(Package(this), 0x055c6e5fu, moneyFormat, bountyTarget);
    SelectAndClear(Package(this), 0x4c3b1536u, ComparisonChild(races, raceTarget));
    SelectAndClear(Package(this), 0x4c3b1537u, ComparisonChild(markers, markerTarget));
    SelectAndClear(Package(this), 0x4c3b1538u, ComparisonChild(bounty, bountyTarget));
    PublishIdentity();
    RefreshChallenge(record);
    PublishCareerTotals();
}
}  // namespace nfs::frontend
