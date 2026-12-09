#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/language/package_text.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/frontend/online/game_room_screen.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/feobject.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL SlotAt1c_78bcc0(void*);
void* SelectByName(const char*, const void*);
}
namespace nfs::str { int ParseInt(const char*, int); }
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
const char* Package(OnlineGameRoomScreen* screen) {
    return static_cast<volatile OnlineGameRoomScreen*>(screen)->base.packageName;
}
using HasText = unsigned char(unsigned);

// Borrowed session fields and the resolved race remain held across UI callbacks.
struct SelectedRoomRace {
    void* entry;
    const char* block;
    race::RaceParameters* parameters;
};
int ParseSetting(const SelectedRoomRace& selected, const char* name) {
    const char* const text = ::nfs::net::ParameterLookup::Find(selected.block, name);
    return str::ParseInt(text, 0);
}
struct ModePresentation { unsigned title, picture; };
ModePresentation PresentationFor(int type) {
    switch (type) {
        case 0: return {0xb94fd70eu, 0x2521e5ebu};
        case 1: return {0x034fa2c1u, 0xe9638d3eu};
        case 2: return {0x6f547e4cu, 0xaaab31e9u};
        case 3: return {0x4930f5fcu, 0x3a015595u};
        default: return {0x001b01ccu, 0x3a015595u};
    }
}
void PublishModeArtwork(OnlineGameRoomScreen* screen, unsigned picture) {
    const char* const package = Package(screen);
    auto* const widget = static_cast<FEObject*>(
        SelectByName(package, reinterpret_cast<const void*>(0xceb82625u)));
    if (widget == nullptr)
        return;
    auto* const fields = static_cast<volatile FEObject*>(widget);
    if (fields->kind == 1 && fields->field_24 != picture) {
        const unsigned flags = fields->flags | 0x02400000u;
        fields->field_24 = picture;
        fields->flags = flags;
    }
}
void PublishRaceIdentity(OnlineGameRoomScreen* screen, const SelectedRoomRace& selected,
                         const ModePresentation& mode) {
    PublishModeArtwork(screen, mode.picture);
    language::SetObjectTextKey(const_cast<char*>(Package(screen)), 0x4b4e3888u, mode.title);
    const unsigned eventText = language::EventTextKey(Text(NFS_AT(rdata_0089D7C4)), selected.parameters);
    if (CodeAt<HasText>(0x0056bc00u)(eventText) != 0) {
        language::SetObjectTextKey(const_cast<char*>(Package(screen)), 0x4b4e3889u, eventText);
    } else {
        const char* const package = Package(screen);
        const char* const event = selected.parameters->EventID();
        FormatPackageText(const_cast<char*>(package), 0x4b4e3889u, event);
    }
}
void PublishLocalisedValue(OnlineGameRoomScreen* screen, unsigned object, unsigned key) {
    const char* const package = Package(screen);
    const char* const text = ::nfs::frontend::language::LookupText(key);
    FormatPackageText(const_cast<char*>(package), object, text);
}
void PublishDistance(OnlineGameRoomScreen* screen, const SelectedRoomRace& selected) {
    const char* unit;
    const char* package;
    long double amount;
    void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
    void* const profile = At<void*>(settings, 0x10);
    if (At<unsigned char>(profile, 0x3b) == 1) {
        unit = ::nfs::frontend::language::LookupText(0x8569a26au);
        package = Package(screen);
        amount = static_cast<long double>(selected.parameters->RaceLengthMeters()) *
                 Global<const float>(NFS_AT(earlySharedFloat0p001));
    } else {
        unit = ::nfs::frontend::language::LookupText(0x867dcfd9u);
        package = Package(screen);
        amount = static_cast<long double>(selected.parameters->RaceLengthMeters()) *
                 Global<const float>(NFS_AT(raceLengthMetresToMiles));
    }
    FormatPackageText(const_cast<char*>(package), 0x4b4e388cu,
                 Text(NFS_AT(rdata_0089DCBC)), static_cast<double>(amount), unit);
}
void PublishRaceFacts(OnlineGameRoomScreen* screen, const SelectedRoomRace& selected) {
    const unsigned char firstValue = static_cast<unsigned char>(
        ParseSetting(selected, Text(NFS_AT(onlineMSettingKey))));
    FormatPackageText(const_cast<char*>(Package(screen)), 0x4b4e388au,
                 Text(NFS_AT(rdata_0089D748, 0x1c)), static_cast<int>(firstValue));
    PublishLocalisedValue(screen, 0x4b4e388bu,
        (At<unsigned>(selected.entry, 0xc) & 0x200u) != 0 ? 0x70e01038u : 0x417b25e4u);
    PublishDistance(screen, selected);
    const unsigned char typeOneValue = static_cast<unsigned char>(
        ParseSetting(selected, Text(NFS_AT(onlineLapCountKey))));
    if (selected.parameters->RaceType() == 1) {
        FormatPackageText(const_cast<char*>(Package(screen)), 0x4b4e388du,
                     Text(NFS_AT(rdata_0089D748, 0x1c)), static_cast<int>(typeOneValue));
    } else {
        PublishLocalisedValue(screen, 0x4b4e388du, 0x7f2f7ad6u);
    }
}
void PublishRoomFlags(OnlineGameRoomScreen* screen, const SelectedRoomRace& selected) {
    PublishLocalisedValue(screen, 0x4b4e388eu,
        (At<unsigned>(selected.entry, 0xc) & 0x800u) != 0 ? 0x417b2604u : 0x70dfe5c2u);
    void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
    PublishLocalisedValue(screen, 0x4b4e388fu,
        At<unsigned char>(settings, 0x15f) != 0 ? 0x417b2604u : 0x70dfe5c2u);
    PublishLocalisedValue(screen, 0x4b4e3890u,
        (At<unsigned>(selected.entry, 0xc) & 0x400u) != 0 ? 0x417b2604u : 0x70dfe5c2u);
}
} // namespace

extern "C" void __attribute__((noipa, force_align_arg_pointer))
OnlineGameRoomPublishRaceDetails(OnlineGameRoomScreen* const volatile* screenCell) {
    void* const entry = SlotAt1c_78bcc0(sweep13::GetSingleton_79bac0());
    if (entry == nullptr) {
        Global<unsigned char>(NFS_AT(data_008F32FC)) = 0;
        return;
    }
    const char* const block = reinterpret_cast<const char*>(static_cast<unsigned char*>(entry) + 0x90);
    const int event = str::ParseInt(::nfs::net::ParameterLookup::Find(
        block, Text(NFS_AT(onlineEventKey))), 0);
    auto* const database = Global<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
    const SelectedRoomRace selected{entry, block, database->FindByEventHash(static_cast<unsigned>(event))};
    const ModePresentation mode = PresentationFor(selected.parameters->RaceType());
    // Native 5395A3 reads the original public receiver word only after resolution.
    OnlineGameRoomScreen* const screen = *screenCell;
    PublishRaceIdentity(screen, selected, mode);
    PublishRaceFacts(screen, selected);
    PublishRoomFlags(screen, selected);
}
// Only the public receiver word is borrowed; native private locals/saves are not copied.
__attribute__((naked)) void OnlineGameRoomScreen::PublishRaceDetails(OnlineGameRoomScreen*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&OnlineGameRoomPublishRaceDetails) : "memory");
}
} // namespace nfs::frontend
NFS_BIND_CODE(0x00539510, nfs::frontend::OnlineGameRoomScreen::PublishRaceDetails);
NFS_DIAGNOSTIC_CODE(0x00539510, nfs::frontend::OnlineGameRoomScreen::PublishRaceDetails);
