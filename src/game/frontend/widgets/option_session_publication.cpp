#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/language/package_text.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/widgets/option_session_row.h"
#include "game/frontend/language/language_services.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}
namespace nfs::str { int Compare(const char*, const char*); int ParseInt(const char*, int); }
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }

namespace nfs::frontend {
namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(address);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const char* Localised(unsigned key) { return ::nfs::frontend::language::LookupText(key); }
const char* Package(OptionScrollScreen* screen) {
    return static_cast<volatile OptionScrollScreen*>(screen)->base.packageName;
}
struct ModePresentation { unsigned picture, title; };
ModePresentation PresentationFor(int type) {
    switch (type) {
        case 0: return {0x2521e5ebu, 0xb94fd70eu};
        case 1: return {0xe9638d3eu, 0x034fa2c1u};
        case 2: return {0xaaab31e9u, 0x6f547e4cu};
        case 3: return {0x3a015595u, 0x4930f5fcu};
        default: return {0x3a015595u, 0x001b01ccu};
    }
}
}

struct OptionScrollScreen::SelectedSession {
    void* entry;
    race::RaceParameters* race;
    unsigned char laps;
};

void* OptionScrollScreen::ResolveSelectedSession() {
    using SelectedText = const char* NFS_THISCALL(void*);
    using Lookup = void* NFS_THISCALL(void*, void*);
    if (CodeAt<SelectedText>(0x00586d90u)(&scrollRegion) == nullptr)
        return nullptr;
    const char* const text = CodeAt<SelectedText>(0x00586d90u)(&scrollRegion);
    if (str::Compare(text, Text(NFS_AT(sharedZeroSentinel))) == 0)
        return nullptr;
    // Each lookup observes the preceding callback; the name offset is unguarded.
    const char* const selected = CodeAt<SelectedText>(0x00586d90u)(&scrollRegion);
    void* const datum = scrollRegion.FindDatum(selected);
    void* const name = reinterpret_cast<void*>(reinterpret_cast<unsigned>(datum) + 0x1cu);
    void* const source = sweep13::GetSingleton_79bac0();
    return CodeAt<Lookup>(0x00796280u)(source, name);
}

void OptionScrollScreen::PublishSessionIdentity(const SelectedSession& selected) {
    using SetPicture = void(void*, unsigned, unsigned);
    using HasText = unsigned char(unsigned);
    const ModePresentation mode = PresentationFor(selected.race->RaceType());
    CodeAt<SetPicture>(0x00527ee0u)(const_cast<char*>(Package(this)), 0xceb82625u, mode.picture);
    language::SetObjectTextKey(const_cast<char*>(Package(this)), 0x116d2d5cu, mode.title);
    const unsigned eventText = language::EventTextKey(Text(NFS_AT(rdata_0089D7C4)), selected.race);
    if (CodeAt<HasText>(0x0056bc00u)(eventText) != 0) {
        language::SetObjectTextKey(const_cast<char*>(Package(this)), 0x4b4e3888u, eventText);
    } else {
        const char* const package = Package(this);
        const char* const event = selected.race->EventID();
        FormatPackageText(const_cast<char*>(package), 0x4b4e3888u, event);
    }
}

void OptionScrollScreen::PublishSessionDistance(const SelectedSession& selected) {
    void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
    void* const profile = At<void*>(settings, 0x10);
    const char* unit;
    long double distance;
    if (At<unsigned char>(profile, 0x3b) == 1) {
        unit = Localised(0x8569a26au);
        distance = static_cast<long double>(selected.race->RaceLengthMeters()) *
                   Global<const float>(NFS_AT(earlySharedFloat0p001));
    } else {
        unit = Localised(0x867dcfd9u);
        distance = static_cast<long double>(selected.race->RaceLengthMeters()) *
                   Global<const float>(NFS_AT(raceLengthMetresToMiles));
    }
    // Native 535F52/535F70 multiply ST0 by m32; only 535F7D stores a QWORD.
    const char* const package = Package(this);
    FormatPackageText(const_cast<char*>(package), 0x4b4e3889u,
                 Text(NFS_AT(rdata_0089DCBC)), static_cast<double>(distance), unit);
}

void OptionScrollScreen::PublishSessionLaps(const SelectedSession& selected) {
    if (selected.race->RaceType() == 1) {
        FormatPackageText(const_cast<char*>(Package(this)), 0x4b4e388au,
                     Text(NFS_AT(rdata_0089D748, 0x1c)), static_cast<int>(selected.laps));
    } else {
        const char* const package = Package(this);
        const char* const text = Localised(0x7f2f7ad6u);
        FormatPackageText(const_cast<char*>(package), 0x4b4e388au, text);
    }
}

void OptionScrollScreen::PublishSessionFlags(const SelectedSession& selected) {
    struct FlagText { unsigned mask, object, enabled, disabled; };
    const FlagText flags[] = {
        {0x800u, 0x4b4e388bu, 0x417b2604u, 0x70dfe5c2u},
        {0x200u, 0x4b4e388cu, 0x70e01038u, 0x417b25e4u},
        {0x2000u, 0x4b4e388du, 0x417b2604u, 0x70dfe5c2u},
        {0x400u, 0x4b4e388eu, 0x417b2604u, 0x70dfe5c2u},
    };
    for (const FlagText& flag : flags) {
        const unsigned state = At<unsigned>(selected.entry, 0xc);
        const char* const package = Package(this);
        const char* const text = Localised((state & flag.mask) != 0 ? flag.enabled : flag.disabled);
        FormatPackageText(const_cast<char*>(package), flag.object, text);
    }
}

void OptionScrollScreen::PublishSessionDetails() {
    void* const entry = ResolveSelectedSession();
    if (entry == nullptr)
        return;
    const char* const block = reinterpret_cast<const char*>(static_cast<unsigned char*>(entry) + 0x90);
    const int event = str::ParseInt(::nfs::net::ParameterLookup::Find(
        block, Text(NFS_AT(onlineEventKey))), 0);
    const unsigned char laps = static_cast<unsigned char>(str::ParseInt(::nfs::net::ParameterLookup::Find(
        block, Text(NFS_AT(onlineLapCountKey))), 0));
    auto* const database = Global<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
    auto* const parameters = static_cast<race::RaceParameters*>(database->FindByEventHash(static_cast<unsigned>(event)));
    if (parameters == nullptr)
        return;
    const SelectedSession selected{entry, parameters, laps};
    PublishSessionIdentity(selected);
    PublishSessionDistance(selected);
    PublishSessionLaps(selected);
    PublishSessionFlags(selected);
}

void OptionScrollScreen::RefreshSessionRow(OptionSessionDatum* datum, int row) {
    using LookupPing = int* NFS_THISCALL(void*, unsigned);
    using Touch = void* NFS_THISCALL(void*, void*);
    using Paint = void NFS_THISCALL(void*, int);
    const unsigned key = static_cast<volatile OptionSessionDatum*>(datum)->key;
    void* const pingSource = sweep13::GetSingleton_79bac0();
    int* const entry = CodeAt<LookupPing>(0x00796220u)(pingSource, key);
    void* const name = reinterpret_cast<void*>(reinterpret_cast<unsigned>(datum) + 0x1cu);
    void* const nameSource = sweep13::GetSingleton_79bac0();
    CodeAt<Touch>(0x00796280u)(nameSource, name);
    if (entry == nullptr) {
        CodeAt<Paint>(0x00537120u)(this, row);
    } else {
        const int ping = *static_cast<volatile int*>(entry);
        if (ping < 0) CodeAt<Paint>(0x00536e60u)(this, row);
        else if (ping <= 0x4b) CodeAt<Paint>(0x005363b0u)(this, row);
        else if (ping <= 0xaf) ShowModeratePing(this, static_cast<unsigned>(row));
        else ShowPoorPing(this, static_cast<unsigned>(row));
    }
}

void OptionScrollScreen::RefreshSessionRows() {
    using Update = void NFS_THISCALL(void*, int);
    auto* datum = static_cast<OptionSessionDatum*>(
        static_cast<volatile OptionScrollScreen*>(this)->scrollRegion.firstVisible);
    for (int row = 1; row <= 9; ++row) {
        RefreshSessionRow(datum, row);
        OptionRowLink* const next = static_cast<volatile OptionSessionDatum*>(datum)->text.listLink.next;
        datum = Opaque(next != nullptr ? reinterpret_cast<OptionSessionDatum*>(
            reinterpret_cast<unsigned>(next) - 4u) : nullptr);
    }
    CodeAt<Update>(0x005926b0u)(&scrollRegion, 1);
    PublishSessionDetails();
}

namespace {
void NFS_THISCALL PublishOptionSessionDetails(void* screen) {
    static_cast<OptionScrollScreen*>(screen)->PublishSessionDetails();
}
void NFS_THISCALL RefreshOptionSessionRows(void* screen) {
    static_cast<OptionScrollScreen*>(screen)->RefreshSessionRows();
}
}
} // namespace nfs::frontend
NFS_BIND_CODE(0x00535dd0, nfs::frontend::PublishOptionSessionDetails);
NFS_DIAGNOSTIC_CODE(0x00535dd0, nfs::frontend::PublishOptionSessionDetails);
NFS_BIND_CODE(0x0054ab00, nfs::frontend::RefreshOptionSessionRows);
NFS_DIAGNOSTIC_CODE(0x0054ab00, nfs::frontend::RefreshOptionSessionRows);
