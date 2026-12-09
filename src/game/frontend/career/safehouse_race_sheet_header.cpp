#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/language/package_text.h"
#include <bit>
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/packed_race_number.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/career/safehouse_race_sheet.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str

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

// A float the game keeps in its own image, read where the original reads it.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

using CountRows = int NFS_THISCALL(void* list, void* until);
using FormatTime = void NFS_THISCALL(int* timer, char* buffer, int flags);
using RaceIconColor = unsigned NFS_THISCALL(void* career, int kind);
using FormatRowHash = unsigned(const char* format, ...);

namespace {

// The object of the package by hash, nothing without a package.
FEObject* FindWidget(void* package, unsigned hash) {
    if (package == nullptr) {
        return nullptr;
    }
    void* const found = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(package));
    if (found == nullptr) {
        return nullptr;
    }
    return static_cast<FEPackage*>(found)->FindObjectByHash(hash);
}

// A text object's colour at +0x24, marked dirty at +0x1C when it changes.
void SetWidgetColor(void* object, unsigned colour) {
    if (object != nullptr && At<int>(object, 0x18) == 1 &&
        At<unsigned>(object, 0x24) != colour) {
        At<unsigned>(object, 0x24) = colour;
        At<unsigned>(object, 0x1c) |= 0x2400000u;
    }
}

}  // namespace

void SafehouseRaceSheet::RefreshHeader() {
    auto* const fields = static_cast<volatile SafehouseRaceSheet*>(this);
    auto* const bytes = reinterpret_cast<unsigned char*>(&races);
    const auto package = [fields] { return const_cast<char*>(fields->base.packageName); };
    const auto until = [fields]() -> void* {
        auto* const row = static_cast<unsigned char*>(fields->races.selected);
        return row != nullptr ? row + 4 : nullptr;
    };
    const auto count = [](void* ring, void* last) {
        return CodeAt<CountRows>(0x0045d3a0u)(ring, last);
    };
    const auto print = &FormatPackageText;
    const auto language = ::nfs::frontend::language::SetObjectTextKey;
    const auto career = [] {
        return At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
    };
    const char* const kNumber = reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c));
    const char* const kCount = reinterpret_cast<const char*>(NFS_AT(rdata_0089D6E8));
    // 0x00547730..0x005477AD: the base header, cursor and row count.
    races.Refresh();
    {
        void* const last = until();
        void* const into = package();
        print(into, 0x5a856a34u, kNumber, count(bytes + 0x10, last));
    }
    {
        void* const into = package();
        print(into, 0x2d4d22c8u, kNumber, count(bytes + 0x10, nullptr));
    }
    const unsigned title = fields->currentBinOnly != 0 ? 0xc948ef80u : 0x6475236du;
    language(package(), 0x78008599u, title);

    // 0x005477AD..0x0054781A: bounty and the career's +0xB4.
    {
        void* const cars = career() + 0x414;
        void* const into = package();
        const int bounty = ::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(cars));
        print(into, 0xb514e2d8u, kCount, ::nfs::frontend::language::LookupText(0xce6b99b1u), bounty);
    }
    {
        const int value = At<int>(career(), 0xb4);
        void* const into = package();
        print(into, 0xf91a59f6u, kCount, ::nfs::frontend::language::LookupText(0x073b79e0u), value);
    }

    // 0x0054781A..0x0054789E: the parameters under the cursor.
    auto* const row = static_cast<SafehouseRaceRow*>(fields->races.selected);
    if (row == nullptr) {
        return;
    }
    race::RaceParameters* const selectedRace = static_cast<volatile SafehouseRaceRow*>(row)->race;
    PublishRaceStatistics(selectedRace);
    PublishVisibleRows();
    RefreshTrackMap();
}

void SafehouseRaceSheet::PublishRaceStatistics(race::RaceParameters* selectedRace) {
    auto* const fields = static_cast<volatile SafehouseRaceSheet*>(this);
    const auto package = [fields] { return const_cast<char*>(fields->base.packageName); };
    const auto print = &FormatPackageText;
    const auto language = ::nfs::frontend::language::SetObjectTextKey;
    const auto career = [] {
        return At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
    };
    const char* const kNumber = reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c));
    const char* const kString = reinterpret_cast<const char*>(NFS_AT(singleStringFormat));
    const char* const kSpeed = reinterpret_cast<const char*>(NFS_AT(rdata_0089E710));
    void* const parameters = selectedRace;
    const auto kind = [](void* value) {
        return static_cast<int>(static_cast<race::RaceParameters*>(value)->RaceType());
    };
    {
        void* const into = package();
        print(into, 0x0013c45eu, reinterpret_cast<const char*>(NFS_AT(rdata_0089E71C)),
              static_cast<double>(
                  static_cast<long double>(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->CashValue())));
    }
    const char* units;
    volatile float length;
    if (career()[0x3b] == 1) {
        units = ::nfs::frontend::language::LookupText(0x8569a26au);
        length = static_cast<float>(
            static_cast<long double>(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->RaceLengthMeters()) *
            Constant(NFS_AT(earlySharedFloat0p001)));
    } else {
        units = ::nfs::frontend::language::LookupText(0x867dcfd9u);
        length = static_cast<float>(
            static_cast<long double>(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->RaceLengthMeters()) *
            Constant(NFS_AT(earlySharedFloat0p001)) * Constant(NFS_AT(rdata_0089B054)));
    }

    // 0x0054789E..0x00547920: laps, length, name and cops.
    {
        void* const into = package();
        print(into, 0x0018b36fu, kNumber,
              static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->LapCount()));
    }
    {
        const float shown = length;
        print(package(), 0x080c9daau,
              reinterpret_cast<const char*>(NFS_AT(rdata_0089DCBC)),
              static_cast<double>(shown), units);
    }
    {
        const unsigned name = ::nfs::frontend::language::EventTextKey(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D7C4)), parameters);
        language(package(), 0x0f2cd475u, name);
    }
    {
        const bool cops = (reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->ReadFlag(0x3918e889u, 11u) != 0);
        language(package(), 0x00009b21u, cops ? 0x61d1c5a5u : 0x73c615a3u);
    }

    // 0x00547920..0x005479B6: three objects hidden.
    FEObject::HideTree(FindWidget(package(), 0x1c8fc866u));
    FEObject::HideTree(FindWidget(package(), 0x7af67920u));
    FEObject::HideTree(FindWidget(package(), 0xbbf970cdu));

    // 0x005479B6..0x00547A99: the best time.
    void* const database = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
    auto* const score = reinterpret_cast<::nfs::race::RaceDatabase*>(database)->FindOrClaimScore(__builtin_bit_cast(unsigned, static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->EventHash())));
    if (kind(parameters) == 0 || kind(parameters) == 1 || kind(parameters) == 2 ||
        kind(parameters) == 3 || kind(parameters) == 4) {
        if (At<float>(score, 0x8) == Constant(NFS_AT(sharedFloatZero))) {
            void* const into = package();
            print(into, 0x8fd41bb4u, ::nfs::frontend::language::LookupText(0x472aa00au));
        } else {
            int timer = ::nfs::math::IntegerConversion::ToInt32(
                static_cast<long double>(At<float>(score, 0x8)) *
                    Constant(NFS_AT(sharedFloat4000)) +
                Constant(NFS_AT(sharedGeneralHalf)));
            char buffer[0x40];
            ::nfs::CodeAt<FormatTime>(0x006547a0u)(&timer, buffer, 0);
            print(package(), 0x8fd41bb4u, kString, buffer);
        }
    } else {
        void* const into = package();
        print(into, 0x8fd41bb4u, kString, ::nfs::frontend::language::LookupText(0x472aa00au));
    }

    // 0x00547A99..0x00547BAE: top and average speed.
    volatile float top;
    volatile float average;
    {
        const bool metric = career()[0x3b] == 1;
        units = ::nfs::frontend::language::LookupText(metric ? 0x8569a25fu : 0x8569ab44u);
        const unsigned factor = metric ? NFS_AT(sharedKilometresPerHourPerMetrePerSecond) : NFS_AT(sharedMilesPerHourPerMetrePerSecond);
        volatile float word;
        word = static_cast<float>(
            static_cast<int>(At<unsigned short>(score, 0xe)));
        unsigned short averageWord;
        {
            const int scale = ::nfs::race::PackedRaceNumber::RatioScale();
            // Native captures the average before the first divide/store and
            // before the second RatioScale callback.
            averageWord = At<unsigned short>(score, 0xc);
            top = static_cast<float>(
                word / static_cast<long double>(scale) * Constant(factor));
        }
        word = static_cast<float>(
            static_cast<int>(averageWord));
        {
            const int scale = ::nfs::race::PackedRaceNumber::RatioScale();
            average = static_cast<float>(
                word / static_cast<long double>(scale) * Constant(factor));
        }
    }
    {
        const float shown = top;
        print(package(), 0xebd7f926u, kSpeed, static_cast<double>(shown),
              units);
    }
    {
        const float shown = average;
        print(package(), 0xde9145fbu, kSpeed, static_cast<double>(shown),
              units);
    }

    // 0x00547BAE..0x00547BD1: the reward.
    {
        void* const into = package();
        print(into, 0x763f4b5bu, reinterpret_cast<const char*>(NFS_AT(rdata_0089D89C)),
              static_cast<double>(
                  static_cast<long double>(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->CashValue())));
    }

    // 0x00547BD1..0x00547C2A: the icon colour.
    {
        void* const into = package();
        const int raceKind = kind(parameters);
        void* const directory = NFS_OBJ(bss_0091CF90, .field_00);
        const unsigned colour = ::nfs::CodeAt<RaceIconColor>(0x0056e090u)(directory, raceKind);
        SetWidgetColor(FindWidget(into, 0xf97ec5d5u), colour);
    }

}

void SafehouseRaceSheet::PublishVisibleRows() {
    auto* const fields = static_cast<volatile SafehouseRaceSheet*>(this);
    void* const self = &races;
    auto* const bytes = reinterpret_cast<unsigned char*>(&races);
    const auto package = [fields] { return const_cast<char*>(fields->base.packageName); };
    const auto count = [](void* ring, void* last) {
        return CodeAt<CountRows>(0x0045d3a0u)(ring, last);
    };
    // 0x00547C2A..0x00547DC0: the visible rows, named by their number.
    int index = 0;
    if (count(bytes + 0x8, nullptr) > 0) {
        do {
            auto* const datum = reinterpret_cast<volatile SafehouseRaceRow*>(
                static_cast<ArrayScroller*>(self)->DatumAt(
                    std::bit_cast<int>(static_cast<unsigned>(fields->races.firstVisible) +
                                       static_cast<unsigned>(index))));
            ++index;
            const unsigned name = ::nfs::Named<FormatRowHash>(&::nfs::str::HashFormatted)(
                reinterpret_cast<const char*>(NFS_AT(rdata_0089D880)), index);
            void* const object = FindWidget(package(), name);
            if (object != nullptr) {
                At<unsigned>(object, 0x1c) |= 0x2400001u;
                if (At<int>(object, 0x18) == 5) {
                    void* child = At<void*>(object, 0x64);
                    int children = At<int>(object, 0x60);
                    if (children > 0) {
                        do {
                            FEObject::HideTree(static_cast<FEObject*>(child));
                            child = At<void*>(child, 0x4);
                        } while (--children != 0);
                    }
                }
            }
            if (datum != nullptr) {
                if (datum->unavailable != 0) {
                    FEObject::ShowTree(FindWidget(package(), name));
                    SetWidgetColor(FindWidget(package(), name), 0x0018ed48u);
                } else if (datum->completed != 0) {
                    FEObject::ShowTree(FindWidget(package(), name));
                    SetWidgetColor(FindWidget(package(), name), 0x028feaddu);
                }
            }
        } while (index < count(bytes + 0x8, nullptr));
    }

}

void SafehouseRaceSheet::RefreshTrackMap() {
    auto* const fields = static_cast<volatile SafehouseRaceSheet*>(this);
    void* const self = &races;
    auto* const bytes = reinterpret_cast<unsigned char*>(&races);
    const auto until = [fields]() -> void* {
        auto* const row = static_cast<unsigned char*>(fields->races.selected);
        return row != nullptr ? row + 4 : nullptr;
    };
    const auto count = [](void* ring, void* last) {
        return CodeAt<CountRows>(0x0045d3a0u)(ring, last);
    };
    // 0x00547DC0..0x00547E23: the track map follows the cursor.
    if (fields->mappedIndex != std::bit_cast<int>(static_cast<unsigned>(count(bytes + 0x10, until())) - 1u) &&
        At<void*>(self, 0x18) != nullptr) {
        ::nfs::frontend::UITrackMapStreamer::Attach(
            reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(bytes + 0xb4),
            At<void*>(At<void*>(self, 0x18), 0x18),
            fields->mapWidget,
            nullptr,
            nullptr);
        fields->mappedIndex = std::bit_cast<int>(static_cast<unsigned>(count(bytes + 0x10, until())) - 1u);
    }
}

}  // namespace nfs::frontend
