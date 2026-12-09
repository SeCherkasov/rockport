#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/engine/frontend_presentation_storage.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/race/status/race_status.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/photofinishscreen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
long double NFS_THISCALL RemainingTime_5fe090(void* self);
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
void MarkSubtree(void* node);
void* NFS_THISCALL FormatElapsedTime_6547a0(void* self, void* sink, unsigned flags);
}  // namespace nfs::frontend
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep09 {
long double NFS_THISCALL BlendByFlag_5ddec0(void* self);
}  // namespace nfs::sweep09

namespace nfs::frontend {
namespace {

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

void* Shift(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
inline long double Wide(float value) { return value; }
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);     // 0.0f
constexpr auto kToKph = NFS_DATA_LOCATION(sharedKilometresPerHourPerMetrePerSecond);    // 3.6f
constexpr auto kToMph = NFS_DATA_LOCATION(sharedMilesPerHourPerMetrePerSecond);    // 2.2369899f
constexpr auto kToKm = NFS_DATA_LOCATION(rdata_008A0298);     // 1.60931f
constexpr auto kToMiles = NFS_DATA_LOCATION(rdata_008A0294);  // 0.27778f
constexpr auto kTicks = NFS_DATA_LOCATION(sharedFloat4000);    // 4000.0f
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);     // 0.5f
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);          // ""
constexpr auto kPercentS = NFS_DATA_LOCATION(singleStringFormat);       // "%s"
constexpr auto kPlusPercentS = NFS_DATA_LOCATION(rdata_008A1B70, 0x38);   // "+%s"
constexpr auto kValueUnit = NFS_DATA_LOCATION(rdata_0089D890);      // "%$0.0f %s"
constexpr auto kNameValue = NFS_DATA_LOCATION(rdata_008A0F18);      // "%s: %$0.0f"
constexpr auto kNameValueUnit = NFS_DATA_LOCATION(rdata_008A26E8);  // "%s: %$0.0f %s"
constexpr auto kTwoNamesValue = NFS_DATA_LOCATION(rdata_008A2718);  // "%s %s %$0.0f %s"
constexpr auto kSpeedTrapSpeed = NFS_DATA_LOCATION(rdata_008A2734);   // "SPEEDTRAP_SPEED"
constexpr auto kBountyText = NFS_DATA_LOCATION(rdata_008A2728);       // "BOUNTY_TEXT"
constexpr auto kTollBoothGroup = NFS_DATA_LOCATION(rdata_008A2704);   // "TOLL_BOOTH_GROUP"
constexpr auto kRivalGroup = NFS_DATA_LOCATION(rdata_008A26F8);       // "RIVAL_GROUP"
constexpr auto kBuildStamp = NFS_DATA_LOCATION(rdata_008A0498);       // "19.8.31"
constexpr unsigned kMilesPerHour = 0x8569ab44u;
constexpr unsigned kKilometresPerHour = 0x8569a25fu;
constexpr unsigned kMissingText = 0x9bb9ccc3u;
constexpr unsigned kBountyFormat = 0x060c058au;
constexpr unsigned kDistanceName = 0x00000474u;
constexpr unsigned kSpeedName = 0x7f54569du;
constexpr unsigned kFinalName = 0xb7f2b3c8u;
constexpr unsigned kTollSpeedRow = 0x8bb39726u;
constexpr unsigned kTollTimeRow = 0x424bb244u;
constexpr unsigned kTollGapRow = 0x8a7f929cu;
constexpr unsigned kRivalRow = 0x37bea03bu;
constexpr unsigned kPlainRow = 0xab6aafddu;
constexpr unsigned kTollWidget = 0x42423e94u;
constexpr unsigned kRivalWidget = 0x9f4df5bbu;
constexpr unsigned kPlainWidget = 0x3d1773ddu;
constexpr unsigned kStampFirst = 0x417b2601u;
constexpr unsigned kStampSecond = 0x1fab5998u;
constexpr unsigned kStampHash = 0x4c54b7eau;
constexpr unsigned kGroupMode = 0x5079c8f8u;
constexpr auto kProfile = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kRace = [] { return ::nfs::race::PublishedRaceStatus::Address(); };
constexpr auto kDriverRun = NFS_DATA_LOCATION(bss_0092FEB0, 0x4);
constexpr auto kDriverCount = NFS_DATA_LOCATION(bss_0092FEB0, 0xc);

using StoreFn = int (const char* screen, unsigned key, const char* format, ...);
using EntryAtFn = void* NFS_THISCALL(void* table, int index);
using AskFn = char NFS_THISCALL(void* driver);
struct DriverResultMethods {
    unsigned char unk_0[0x24];
    AskFn* acceptsSummary;
};
static_assert(offsetof(DriverResultMethods, acceptsSummary) == 0x24);
using PrintFn = int(char* destination, unsigned size, const char* format, ...);
using InGroupFn = char(const char* screen, unsigned key, unsigned mode);
using PostTextFn = void(const char* screen, const char* prefix, unsigned one,
                        unsigned first, unsigned second, unsigned hash);

// Borrowed race result prefix. The table owns/copies 0x65 words; this view
// describes only fields consumed by this screen, not an allocation extent.
struct RaceResultView {
    unsigned driverKey;
    unsigned char unk_4[0x100];
    float distance;
    unsigned char unk_108[0x18];
    unsigned speedWord;
    unsigned char unk_124[0x28];
    unsigned char span[1];
};
static_assert(offsetof(RaceResultView, distance) == 0x104);
static_assert(offsetof(RaceResultView, speedWord) == 0x120);
static_assert(offsetof(RaceResultView, span) == 0x14c);

race::RaceStatus* CurrentRace() { return Global<race::RaceStatus*>(NFS_LOCATION_ADDRESS(kRace)); }
const race::RaceParameters* ActiveParameters() {
    return static_cast<const race::RaceParameters*>(At<void*>(CurrentRace(), 0x1968));
}
const char* TextOf(unsigned key) {
    unsigned found = FindByHash(0, key);
    if (found == 0) found = FindByHash(0, kMissingText);
    return reinterpret_cast<const char*>(found);
}
bool WantsMetric() {
    return At<unsigned char>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kProfile)), 0x10), 0x3b) == 1;
}

volatile RaceResultView* SelectRaceResult() {
    void* const head = CodeAt<EntryAtFn>(0x005dbed0u)(CurrentRace(), 0);
    if (race::RaceStatus::ReadRacerCount(CurrentRace()) <= 0) return static_cast<volatile RaceResultView*>(head);
    int index = 0;
    for (;;) {
        void* const record = CodeAt<EntryAtFn>(0x005dbed0u)(CurrentRace(), index);
        CopyWords(head, record, 0x65);
        void* driver = nullptr;
        const unsigned key = static_cast<volatile RaceResultView*>(head)->driverKey;
        if (key != 0) {
            // Native obtains the count before the run pointer.
            const unsigned count = Global<unsigned>(NFS_LOCATION_ADDRESS(kDriverCount));
            void* const run = Global<void*>(NFS_LOCATION_ADDRESS(kDriverRun));
            void* const pair = stl::FindPairByKey_5d51f0(run, Shift(run, count * 8), key);
            if (pair != nullptr) driver = At<void*>(pair, 4);
        }
        void* const asked = Opaque(driver);
        auto* const methods = At<volatile DriverResultMethods*>(asked, 0);
        if (methods->acceptsSummary(asked) != 0) break;
        ++index;
        if (index >= race::RaceStatus::ReadRacerCount(CurrentRace())) break;
    }
    return static_cast<volatile RaceResultView*>(head);
}

struct SummaryRows {
    PhotoFinishScreen& screen;
    const char* Package() const {
        return static_cast<volatile PhotoFinishScreen&>(screen).base.packageName;
    }
    void PublishTrap(unsigned units);
    void PublishRace(unsigned units);
    void PublishRaceRow(unsigned row, unsigned units, float speed, const char* line);
    void PublishBuildStamp();
};

void SummaryRows::PublishTrap(unsigned units) {
    // Keep the extended speed through the lookup, then round only at the
    // original vararg double boundary.
    volatile long double speed = Wide(static_cast<volatile float&>(PhotoTrapSpeed())) *
        Constant(units == kKilometresPerHour ? NFS_LOCATION_ADDRESS(kToKph) : NFS_LOCATION_ADDRESS(kToMph));
    const char* const unitText = TextOf(units);
    const char* package = Package();
    volatile double roundedSpeed = static_cast<double>(speed);
    const unsigned speedKey = str::Hash(Text(NFS_LOCATION_ADDRESS(kSpeedTrapSpeed)));
    ::nfs::frontend::FormatPackageText(package, speedKey, Text(NFS_LOCATION_ADDRESS(kValueUnit)),
        roundedSpeed, unitText);
    const char* const format = TextOf(kBountyFormat);
    const long double bountyValue = Wide(static_cast<volatile float&>(PhotoTrapBounty()));
    package = Package();
    const int bounty = math::IntegerConversion::ToInt32(bountyValue);
    const unsigned bountyKey = str::Hash(Text(NFS_LOCATION_ADDRESS(kBountyText)));
    ::nfs::frontend::FormatPackageText(package, bountyKey, format, bounty);
}

void SummaryRows::PublishRaceRow(unsigned row, unsigned units, float speed, const char* line) {
    const auto* const parameters = ActiveParameters();
    if (parameters != nullptr && static_cast<int>(parameters->RaceType()) == 5) {
        const char* const unitText = TextOf(units);
        const char* const name = TextOf(kSpeedName);
        const char* const package = Package();
        ::nfs::frontend::FormatPackageText(package, row, Text(NFS_LOCATION_ADDRESS(kNameValueUnit)),
            name, static_cast<double>(speed), unitText);
    } else {
        ::nfs::frontend::FormatPackageText(Package(), row, Text(NFS_LOCATION_ADDRESS(kPercentS)), line);
    }
}

void SummaryRows::PublishRace(unsigned units) {
    volatile RaceResultView* const record = SelectRaceResult();
    volatile float roundedFinal = ActiveParameters()->CashValue();
    const float finalValue = roundedFinal;
    float speed;
    StoreWord(&speed, 0, record->speedWord);
    volatile float roundedDistance = Wide(record->distance) * Constant(NFS_LOCATION_ADDRESS(kToMph));
    float distance = roundedDistance;
    if (WantsMetric()) {
        volatile float rounded = Wide(distance) * Constant(NFS_LOCATION_ADDRESS(kToKm));
        distance = rounded;
    } else {
        volatile float rounded = Wide(speed) * Constant(NFS_LOCATION_ADDRESS(kToMiles)) * Constant(NFS_LOCATION_ADDRESS(kToMph));
        speed = rounded;
    }
    char remaining[0x20];
    char elapsed[0x20];
    // Both providers return ST0; no float store exists before their multiply.
    int ticks = math::IntegerConversion::ToInt32(
        RemainingTime_5fe090(CurrentRace()) * Constant(NFS_LOCATION_ADDRESS(kTicks)) + Constant(NFS_LOCATION_ADDRESS(kHalf)));
    FormatElapsedTime_6547a0(&ticks, remaining, 0);
    void* const span = const_cast<unsigned char*>(record->span);
    ticks = math::IntegerConversion::ToInt32(
        sweep09::BlendByFlag_5ddec0(span) * Constant(NFS_LOCATION_ADDRESS(kTicks)) + Constant(NFS_LOCATION_ADDRESS(kHalf)));
    FormatElapsedTime_6547a0(&ticks, elapsed, 0);
    char line[0x40];
    const char* const unitText = TextOf(units);
    const char* const distanceName = TextOf(kDistanceName);
    CodeAt<PrintFn>(0x004647e0u)(line, sizeof(line), Text(NFS_LOCATION_ADDRESS(kTwoNamesValue)),
        elapsed, distanceName, static_cast<double>(distance), unitText);

    const char* package = Package();
    const unsigned toll = str::Hash(Text(NFS_LOCATION_ADDRESS(kTollBoothGroup)));
    unsigned widget;
    if (CodeAt<InGroupFn>(0x00524a10u)(package, toll, kGroupMode) != 0) {
        const char* const unitsText = TextOf(units);
        ::nfs::frontend::FormatPackageText(Package(), kTollSpeedRow, Text(NFS_LOCATION_ADDRESS(kValueUnit)),
            static_cast<double>(distance), unitsText);
        ::nfs::frontend::FormatPackageText(Package(), kTollTimeRow, Text(NFS_LOCATION_ADDRESS(kPercentS)), elapsed);
        ::nfs::frontend::FormatPackageText(Package(), kTollGapRow, Text(NFS_LOCATION_ADDRESS(kPlusPercentS)), remaining);
        widget = kTollWidget;
    } else {
        package = Package();
        const unsigned rival = str::Hash(Text(NFS_LOCATION_ADDRESS(kRivalGroup)));
        if (CodeAt<InGroupFn>(0x00524a10u)(package, rival, kGroupMode) != 0) {
            PublishRaceRow(kRivalRow, units, speed, line);
            widget = kRivalWidget;
        } else {
            PublishRaceRow(kPlainRow, units, speed, line);
            widget = kPlainWidget;
        }
    }
    if (finalValue > Constant(NFS_LOCATION_ADDRESS(kZero)) && At<unsigned>(CurrentRace(), 0x1964) != 0) {
        const char* const name = TextOf(kFinalName);
        ::nfs::frontend::FormatPackageText(Package(), widget, Text(NFS_LOCATION_ADDRESS(kNameValue)), name,
            static_cast<double>(finalValue));
    } else {
        MarkSubtree(FEPackage::FindCurrentObjectByHash(Package(), widget));
    }
}
void SummaryRows::PublishBuildStamp() {
    const auto* const parameters = ActiveParameters();
    if (parameters == nullptr) return;
    const unsigned stamp = HashString(Text(NFS_LOCATION_ADDRESS(kBuildStamp)));
    if (static_cast<unsigned>(parameters->EventHash()) != stamp) return;
    CodeAt<PostTextFn>(0x00598a60u)(Package(), Text(NFS_LOCATION_ADDRESS(kEmpty)), 1,
        kStampFirst, kStampSecond, kStampHash);
    void* const profile = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kProfile)), 0x10);
    At<unsigned>(profile, 0xac) |= 0x2000u;
}
} // namespace

void PhotoFinishScreen::PublishSummary() {
    FEManager::Current()->allowControllerPromptsDuringSimulation = 1;
    const unsigned units = WantsMetric() ? kKilometresPerHour : kMilesPerHour;
    SummaryRows rows{*this};
    if (static_cast<volatile PhotoFinishScreen*>(this)->mode == 2) rows.PublishTrap(units);
    else rows.PublishRace(units);
    rows.PublishBuildStamp();
}
} // namespace nfs::frontend
