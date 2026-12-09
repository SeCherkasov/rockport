#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/frontend/screens/track_selection_detail.h"

namespace nfs::frontend {
using namespace track_selection_detail;
namespace {
void Post(const char* package, unsigned field, unsigned message) {
    CodeAt<PostEventFn>(0x00525220u)(package, field, message);
}
}
void TrackSelectionScreen::PublishControls() {
    SetTagged_515bb0(SelectNodeOfKind1_5251a0(Screen(this), reinterpret_cast<const void*>(0x091c4a50u)), 0x5bc);
    SetTagged_515bb0(SelectNodeOfKind1_5251a0(Screen(this), reinterpret_cast<const void*>(0x2d145be3u)), 0x682);
    void* const settings = RecordAt_56dbe0(Config(), 0xb);
    unsigned regionName = 0;
    switch (At<unsigned char>(settings, 0xd)) {
    case 0: regionName = 0xa6850651u; break;
    case 1: regionName = 0xa5c20e7du; break;
    case 2: regionName = 0x8663faefu; break;
    case 3: regionName = 0x632dd19bu; break;
    default: break;
    }
    Post(Screen(this), 0x78008599u, regionName);
    Post(Screen(this), 0x4510987fu, regionName);

    auto* const selected = View(this)->selected;
    const char* const positionPackage = Screen(this);
    const unsigned position = stl::RingPositionOf(&tracks, selected);
    ::nfs::frontend::FormatPackageText(positionPackage, 0x6f25a248u, Text(NFS_AT(rdata_0089D748, 0x1c)), position);
    const char* const countPackage = Screen(this);
    const unsigned count = stl::RingPositionOf(&tracks, nullptr);
    ::nfs::frontend::FormatPackageText(countPackage, 0xb2037bdcu, Text(NFS_AT(rdata_0089D748, 0x1c)), count);

    const unsigned mode = At<unsigned>(Config(), 0x18);
    const char* const modePackage = Screen(this);
    const unsigned modeName = HashFor_56e010(mode);
    Post(modePackage, 0xb5154998u, modeName);
    ClearNamed(this, 0x6b67d70bu);
}
void TrackSelectionScreen::PublishEmpty() {
    ::nfs::frontend::FormatPackageText(Screen(this), 0x6f25a248u, Text(NFS_AT(zeroDigitToken)));
    ::nfs::frontend::FormatPackageText(Screen(this), 0xb2037bdcu, Text(NFS_AT(zeroDigitToken)));
    ::nfs::frontend::FormatPackageText(Screen(this), 0x5e7b09c9u, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::frontend::FormatPackageText(Screen(this), 0x0dfb7a2eu, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::frontend::FormatPackageText(Screen(this), 0xb5154999u, Text(NFS_AT(rdata_0089C320, 0x8)));
    const char* const package = Screen(this);
    const char* const unknown = ::nfs::frontend::language::LookupText(0x472aa00au);
    ::nfs::frontend::FormatPackageText(package, 0xb515499cu, Text(NFS_AT(singleStringFormat)), unknown);
    Post(Screen(this), 0x68215623u, 0xf9c0519au);
    MarkNamed(this, 0x73dcb662u);
}
void TrackSelectionScreen::PublishRival(char* text) {
    auto* const row = View(this)->selected;
    if (At<unsigned char>(row, 0xc) == 0) {
        MarkNamed(this, 0x6b67d70bu);
        ClearNamed(this, 0x73dcb662u);
        return;
    }
    const unsigned firstGroup = At<unsigned>(row, 0x10);
    str::FormatIgnoringSize(text, 0x80, Text(NFS_AT(rdata_008B75C4)), firstGroup);
    const unsigned group = At<unsigned>(View(this)->selected, 0x10);
    const char* const package = Screen(this);
    const unsigned aliasHash = str::HashUpperUnsigned(text);
    const char* const alias = ::nfs::frontend::language::LookupText(aliasHash);
    const char* const format = ::nfs::frontend::language::LookupText(0xbd563be5u);
    ::nfs::frontend::FormatPackageText(package, 0x68215623u, format, alias, group);
    MarkNamed(this, 0x73dcb662u);
}
void TrackSelectionScreen::PublishTrackName() {
    const unsigned named = ::nfs::frontend::language::EventTextKey(Text(NFS_AT(rdata_0089D7C4)), View(this)->selectedRace);
    if (HasString_56bc00(named)) {
        Post(Screen(this), 0x5e7b09c9u, named);
        Post(Screen(this), 0x0dfb7a2eu, named);
    } else {
        auto* const firstRace = View(this)->selectedRace;
        const char* const firstPackage = Screen(this);
        const char* const firstName = firstRace->EventID();
        ::nfs::frontend::FormatPackageText(firstPackage, 0x5e7b09c9u, firstName);
        auto* const secondRace = View(this)->selectedRace;
        const char* const secondPackage = Screen(this);
        const char* const secondName = secondRace->EventID();
        ::nfs::frontend::FormatPackageText(secondPackage, 0x0dfb7a2eu, secondName);
    }
    MarkNamed(this, 0xbbf970cdu);
}
void TrackSelectionScreen::PublishStatistics(char* text) {
    const char* lengthUnit;
    const char* speedUnit;
    unsigned divisorBits;
    if (Metric()) {
        lengthUnit = ::nfs::frontend::language::LookupText(0x8569a26au);
        speedUnit = ::nfs::frontend::language::LookupText(0x8569a25fu);
        divisorBits = 0x447a0000u;
    } else {
        lengthUnit = ::nfs::frontend::language::LookupText(0x867dcfd9u);
        speedUnit = ::nfs::frontend::language::LookupText(0x8569ab44u);
        divisorBits = 0x44c92ae1u;
    }
    auto* const measuredRace = View(this)->selectedRace;
    const char* const lengthPackage = Screen(this);
    // Native5FB850 answers in ST0; division stays wide until the double
    // vararg publication at7AB171. Do not insert a float store here.
    const long double length = CodeAt<long double NFS_THISCALL(const ::nfs::race::RaceParameters*)>(0x005fb850u)(measuredRace);
    const float divisor = __builtin_bit_cast(float, divisorBits);
    ::nfs::frontend::FormatPackageText(lengthPackage, 0xb5154999u,
        Text(NFS_AT(rdata_0089DCBC)), static_cast<double>(length / divisor), lengthUnit);

    auto* const scoredRace = View(this)->selectedRace;
    auto* const database = World();
    const unsigned event = scoredRace->EventHash();
    auto* const record = database->FindOrClaimScore(event);
    if (KindOf(this) == 0 || KindOf(this) == 1 || KindOf(this) == 2 ||
        KindOf(this) == 3 || KindOf(this) == 4) {
        const long double ticksWide = Wide(At<float>(record, 8)) *
            Global<float>(NFS_AT(sharedFloat4000)) + Global<float>(NFS_AT(sharedGeneralHalf));
        // Native_ftol produces64 bits; the displayed count uses its low word.
        int ticks = math::IntegerConversion::ToInt32(ticksWide);
        FormatElapsedTime_6547a0(&ticks, text, 0);
        ::nfs::frontend::FormatPackageText(Screen(this), 0xb515499cu, Text(NFS_AT(singleStringFormat)), text);
    } else if (KindOf(this) == 5) {
        unsigned shownBits;
        if (Metric()) {
            shownBits = At<unsigned>(record, 8);
        } else {
            const long double converted = Wide(At<float>(record, 8)) *
                Global<float>(NFS_AT(rdata_008A0294)) * Global<float>(NFS_AT(sharedMilesPerHourPerMetrePerSecond));
            volatile float rounded = converted;
            const float held = rounded;
            shownBits = __builtin_bit_cast(unsigned, held);
        }
        Post(Screen(this), 0x28462c64u, 0x0512e823u);
        // The metric path holds only raw bits before this callback; native
        // first FLD is7AB254 after the event publication.
        const float shown = __builtin_bit_cast(float, shownBits);
        const double published = static_cast<double>(shown);
        const char* const speedPackage = Screen(this);
        ::nfs::frontend::FormatPackageText(speedPackage, 0xb515499cu,
            Text(NFS_AT(rdata_0089D890)), published, speedUnit);
    } else {
        const char* const package = Screen(this);
        const char* const unknown = ::nfs::frontend::language::LookupText(0x472aa00au);
        ::nfs::frontend::FormatPackageText(package, 0xb515499cu, Text(NFS_AT(singleStringFormat)), unknown);
    }
}
void TrackSelectionScreen::PublishRaceTypeIcon() {
    if (KindOf(this) == 1 || KindOf(this) == 3)
        Post(Screen(this), 0x28462c64u, 0xc5b5a177u);
    auto* const race = View(this)->selectedRace;
    const char* const package = Screen(this);
    const unsigned kind = race->RaceType();
    const unsigned token = TokenFor_56e090(kind);
    SetField24_515b90(SelectNodeOfKind1_5251a0(package, reinterpret_cast<const void*>(0x08007b4cu)), token);
}
void TrackSelectionScreen::PublishFields() {
    char text[0x80];
    PublishControls();
    if (View(this)->selectedRace == nullptr) {
        PublishEmpty();
        return;
    }
    PublishRival(text);
    PublishTrackName();
    PublishStatistics(text);
    PublishRaceTypeIcon();
}
} // namespace nfs::frontend
