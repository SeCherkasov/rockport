#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/widgets/two_stage_slider.h"
#include "game/containers/linked_list.h"
#include "game/frontend/garage/car_viewer.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/blacklist_roll_screen.h"
#include "game/frontend/widgets/slider_control.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/parameters/custom_race.h"
#include "game/race/parameters/custom_race_settings.h"
#include "game/race/database/race_database.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::attrib {
bool Physics_Upgrades_SetLevel(CollectionHandle*, unsigned, int);
void NFS_THISCALL HandleRelease(CollectionHandle*);
}
namespace nfs::math { unsigned RandomBelow(unsigned); }
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void*, const void*);
void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned);
}
namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashUpperUnsigned(const char*);
}
namespace nfs::frontend {
int IndexOfBit_572ff0(unsigned);
void NFS_THISCALL FECustomizationRecord_WriteRideIntoRecord(void*, void*);
void NFS_THISCALL RideInfo_SetRandomParts(void*);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
void Teardown_57eca0();
void* FieldOfNamed_591e90(const char*);
void* NFS_THISCALL CopyTail_56f160(void*, void*);
void* NFS_THISCALL Dispatch_4ae8f0(void*, int);
void* NFS_THISCALL RecordAt_56dbe0(void*, int);
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
void NFS_STDCALL RollOpponent_56dcb0(void*, int);
void NFS_THISCALL Init_56e5b0(void*);
bool HasString_56bc00(unsigned);
unsigned NFS_STDCALL HashFor_56e010(unsigned);
unsigned NFS_STDCALL TokenFor_56e090(unsigned);
unsigned NFS_THISCALL MakerLogo_591330(void*);
unsigned NFS_THISCALL SecondaryLogo_591240(void*);
void SetField24_515b90(void*, unsigned);
void* SelectNodeOfKind1_5251a0(const char*, const void*);

namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const char* Package(BlacklistRollScreen* screen) {
    return static_cast<volatile BlacklistRollScreen*>(screen)->base.packageName;
}
void* CarTable() {
    return static_cast<unsigned char*>(Field<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10)) + 0x414;
}
using FindRecordFn = void* NFS_THISCALL(void*, unsigned);
using PublishWordFn = void(const char*, unsigned, unsigned);
using PublishTextFn = int(const char*, unsigned, const char*, ...);
#define ROLL_PUSH(value) "pushl " value "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define ROLL_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
}

struct BlacklistRollScreen::Lifetime {
    BlacklistRollScreen* volatile screen;
    const volatile unsigned* setupCell;
    volatile unsigned credits = 0;
};
struct BlacklistRollScreen::Creation {
    const volatile unsigned* setupCell;
    void* volatile block = nullptr;
    BlacklistRollScreen* volatile result = nullptr;
    volatile bool armed = false;
};
struct BlacklistRollScreen::HandleOperation {
    BlacklistRollScreen* volatile screen;
    void* volatile table;
    nfs::attrib::CollectionHandle handle;
    volatile HandleCredit active = HandleCredit::None;
};

void BlacklistRollScreen::ReleaseOne(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const unsigned credit = state.credits;
    state.credits = credit - 1;
    auto* const screen = state.screen;
    switch (credit) {
        case 6: reinterpret_cast<TwoStageSlider*>(&screen->sliders[2])->Destroy(); break;
        case 5: reinterpret_cast<TwoStageSlider*>(&screen->sliders[1])->Destroy(); break;
        case 4: reinterpret_cast<TwoStageSlider*>(&screen->sliders[0])->Destroy(); break;
        case 3: reinterpret_cast<::nfs::containers::RingLinks*>(&screen->races)->ClearRuntimeNodes(); break;
        case 2: reinterpret_cast<::nfs::containers::RingLinks*>(&screen->rivals)->ClearRuntimeNodes(); break;
        case 1: screen->base.Destroy(); break;
    }
}
void BlacklistRollScreen::ReleaseLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credits == 0) return;
    // A throwing member cleanup still leaves every earlier credit protected.
    platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseLifetime, payload);
    ReleaseLifetime(payload);
}
void BlacklistRollScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    using BaseFn = void* NFS_THISCALL(void*, void*);
    CodeAt<BaseFn>(0x00586290u)(screen, reinterpret_cast<void*>(*state.setupCell));
    state.credits = 1;
    static_cast<volatile BlacklistRollScreen*>(screen)->base.table = NFS_AT(rdata_008B7FA0);
    screen->rivals.next = screen->rivals.previous = reinterpret_cast<Node*>(&screen->rivals);
    screen->currentRival = nullptr;
    screen->races.next = screen->races.previous = reinterpret_cast<Node*>(&screen->races);
    screen->currentRace = nullptr;
    state.credits = 3;  // Native state 1 has no intervening callback.
    screen->settings.unk_0 = 0;
    Init_56e5b0(&screen->settings);
    screen->rollCount = 0;
    reinterpret_cast<SliderControl*>(&screen->sliders[0])->Initialize();
    screen->sliders[0].table = NFS_AT(rdata_0089B070, 0x28);
    state.credits = 4;
    reinterpret_cast<SliderControl*>(&screen->sliders[1])->Initialize();
    screen->sliders[1].table = NFS_AT(rdata_0089B070, 0x28);
    state.credits = 5;
    reinterpret_cast<SliderControl*>(&screen->sliders[2])->Initialize();
    screen->sliders[2].table = NFS_AT(rdata_0089B070, 0x28);
    state.credits = 6;
    RefillChoices(screen);
    BindSliders(screen);
    state.credits = 0;
}
BlacklistRollScreen* BlacklistRollScreen::InitializeArguments(BlacklistRollScreen* screen,
                                                            const volatile unsigned* setupCell) {
    Lifetime state{screen, setupCell};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseLifetime, &state);
    return state.screen;
}
BlacklistRollScreen* NFS_THISCALL BlacklistRollScreen::Initialize(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" ROLL_PUSH("%%eax") ROLL_PUSH("%%ecx")
        "call %P[entry]\n\t" ROLL_ADD("8") "ret $4"
        : : [entry] "i"(&InitializeArguments) : "memory");
}
void BlacklistRollScreen::DrainRing(Links* incoming) {
    Links* volatile head = incoming;
    for (;;) {
        auto* const node = head->next;
        if (node == reinterpret_cast<Node*>(head)) return;
        auto* const next = node->next;
        auto* const previous = node->previous;
        previous->next = next;
        next->previous = previous;
        CodeAt<void(void*)>(0x00652b00u)(node);
    }
}
void NFS_THISCALL BlacklistRollScreen::Destroy(BlacklistRollScreen* screen) {
    BlacklistRollScreen* volatile held = screen;
    static_cast<volatile BlacklistRollScreen*>(held)->base.table = NFS_AT(rdata_008B7FA0);
    held->sliders[2].table = NFS_AT(rdata_0089B070);
    held->sliders[1].table = NFS_AT(rdata_0089B070);
    held->sliders[0].table = NFS_AT(rdata_0089B070);
    DrainRing(&held->races);
    DrainRing(&held->rivals);
    held->base.Destroy();
}
void BlacklistRollScreen::ReleaseHandle(void* payload) {
    auto& state = *static_cast<HandleOperation*>(payload);
    const HandleCredit active = state.active;
    state.active = HandleCredit::None;
    // Native alternative states use different cleanup relays for the two handles.
    if (active == HandleCredit::Race) ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&state.handle));
    if (active == HandleCredit::Frontend) ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&state.handle));
}
void BlacklistRollScreen::StartRaceAgainstRival(BlacklistRollScreen* screen) {
    HandleOperation state;
    state.screen = screen;
    state.table = nullptr;
    platform::RunWithRuntimeCleanup(RaceWithHandle, ReleaseHandle, &state);
}
void BlacklistRollScreen::RaceWithHandle(void* payload) {
    auto& state = *static_cast<HandleOperation*>(payload);
    auto* const screen = state.screen;
    Field<unsigned>(RecordAt_56dbe0(Global<void*>(NFS_AT(bss_0091CF90)), 0xb), 0x10) = 0x12345678u;
    void* const table = CarTable();
    void* const mine = CodeAt<FindRecordFn>(0x0056ecc0u)(table, 0x12345678u);
    void* const rival = CodeAt<FindRecordFn>(0x0056ecc0u)(table, screen->currentRival->key);
    CopyTail_56f160(mine, rival);
    const unsigned char which = Field<unsigned char>(mine, 0x10);
    Field<unsigned>(mine, 0xc) = 0xf0020u;
    void* const custom = RecordAt_56f100(table, which);
    FECustomizationRecord_WriteRideIntoRecord(custom, reinterpret_cast<void*>(NFS_AT(bss_009BA088)));
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(&state.handle, Field<unsigned>(mine, 8));
    state.active = HandleCredit::Race;
    UpgradeVehicle(&state.handle);
    using WriteFn = void NFS_THISCALL(void*, void*);
    CodeAt<WriteFn>(0x0056f230u)(custom, &state.handle);
    auto* const race = nfs::race::RaceDatabase::CreateCustomRace(
        reinterpret_cast<nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())),
        reinterpret_cast<nfs::race::RaceParameters*>(screen->currentRace->key));
    (void)Global<void*>(NFS_AT(bss_0091CF90));
    nfs::race::CustomRace::ApplySavedSettings(
        reinterpret_cast<nfs::race::CustomRace*>(race),
        reinterpret_cast<const volatile nfs::race::CustomRaceSettings*>(&screen->settings));
    reinterpret_cast<nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->SelectCurrentRace(race, 0);
    nfs::race::RaceDatabase::RetireCustomRace(
        reinterpret_cast<nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())), race);
    Teardown_57eca0();
    state.active = HandleCredit::None;
    nfs::attrib::HandleRelease(&state.handle);
}
void BlacklistRollScreen::ShowRivalRide(BlacklistRollScreen* screen) {
    HandleOperation state;
    state.screen = screen;
    state.table = nullptr;
    platform::RunWithRuntimeCleanup(RideWithHandle, ReleaseHandle, &state);
}
void BlacklistRollScreen::RideWithHandle(void* payload) {
    auto& state = *static_cast<HandleOperation*>(payload);
    state.table = CarTable();
    auto* const screen = state.screen;
    BindFrontendHandle(&state.handle, state.table, screen->currentRival->key);
    state.active = HandleCredit::Frontend;
    PrintRivalName(screen, &state.handle);
    alignas(16) unsigned char ride[0x310];
    RideInfo::Initialize(reinterpret_cast<RideInfo*>(ride), 0xffffffffu, 0, 0, 0);
    ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(state.table), screen->currentRival->key,
        0, ride);
    RideInfo::SetRandomPaint(reinterpret_cast<RideInfo*>(ride));
    RideInfo_SetRandomParts(ride);
    ::nfs::frontend::CarViewer::SetRideInfo(ride, 1, 0);
    state.active = HandleCredit::None;
    nfs::attrib::HandleRelease(&state.handle);
}
void BlacklistRollScreen::BeginRoll(BlacklistRollScreen* incoming) {
    BlacklistRollScreen* volatile screen = incoming;
    auto* const rivals = &screen->rivals;
    const unsigned rivalCount = nfs::stl::RingPositionOf(rivals, nullptr);
    screen->currentRival = static_cast<Node*>(nfs::stl::RingNodeAt_45d380(
        rivals, nfs::math::RandomBelow(rivalCount)));
    auto* const races = &screen->races;
    const unsigned raceCount = nfs::stl::RingPositionOf(races, nullptr);
    screen->currentRace = static_cast<Node*>(nfs::stl::RingNodeAt_45d380(
        races, nfs::math::RandomBelow(raceCount)));
    screen->rollCount = 30;
    void* const garage = Field<void*>(FieldOfNamed_591e90(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8))), 0x34);
    if (garage != nullptr) Field<unsigned>(garage, 0x574) = 0;
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_AT(publishedFrontendController))), 0xa05a328eu,
        nullptr, 0);
    SelectChildByKey_524920(Package(screen), reinterpret_cast<const void*>(0xfe8fdbf7u),
        reinterpret_cast<const void*>(0x0016a259u), 1);
}
void BlacklistRollScreen::AdvanceRoll(BlacklistRollScreen* incoming) {
    BlacklistRollScreen* volatile screen = incoming;
    if (static_cast<int>(screen->rollCount) <= 0) return;
    Node* next = screen->currentRival->next;
    if (next == reinterpret_cast<Node*>(&screen->rivals)) next = screen->rivals.next;
    screen->currentRival = next;
    next = screen->currentRace->next;
    if (next == reinterpret_cast<Node*>(&screen->races)) next = screen->races.next;
    screen->currentRace = next;
    RollOpponent_56dcb0(&screen->settings,
        reinterpret_cast<nfs::race::RaceParameters*>(next->key)->RaceType());
    PublishFields(screen);
    screen->rollCount = screen->rollCount - 1u;
    Dispatch_4ae8f0(Global<void*>(NFS_AT(bss_00911FA8)), 0x8b);
    if (screen->rollCount == 0) ShowRivalRide(screen);
}
void BlacklistRollScreen::DispatchArguments(BlacklistRollScreen* screen, const volatile unsigned* arguments) {
    switch (static_cast<Notification>(arguments[0])) {
        case Notification::SwitchPackage:
            ::nfs::frontend::ScreenPackageStack::Switch(Global<void*>(NFS_AT(publishedFrontendController)),
                reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089D1F0)), nullptr, nullptr, 0);
            break;
        case Notification::DiscardPort: {
            const unsigned port = arguments[2];
            ::nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort(0, static_cast<unsigned>(IndexOfBit_572ff0(port)));
            break;
        }
        case Notification::BeginRoll: BeginRoll(screen); break;
        case Notification::StartRace: StartRaceAgainstRival(screen); break;
        case Notification::AdvanceRoll: AdvanceRoll(screen); break;
    }
}
void NFS_THISCALL BlacklistRollScreen::Notify(BlacklistRollScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" ROLL_PUSH("%%eax") ROLL_PUSH("%%ecx")
        "call %P[entry]\n\t" ROLL_ADD("8") "ret $16"
        : : [entry] "i"(&DispatchArguments) : "memory");
}

void BlacklistRollScreen::PublishLogo(BlacklistRollScreen* incoming, void* record, unsigned key, bool secondary) {
    BlacklistRollScreen* volatile screen = incoming;
    const unsigned wanted = secondary ? SecondaryLogo_591240(record) : MakerLogo_591330(record);
    using FindTextureFn = void*(unsigned, unsigned, unsigned);
    const bool found = CodeAt<FindTextureFn>(0x00503400u)(wanted, 0, 0) != nullptr;
    const char* volatile package = Package(screen);
    const unsigned logo = found ? wanted : nfs::str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_008B7B28)));
    PublishIntoKind1(package, key, logo);
}
void BlacklistRollScreen::PublishRivalLogos(BlacklistRollScreen* incoming) {
    BlacklistRollScreen* volatile screen = incoming;
    void* const shell = Field<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
    void* const record = CodeAt<FindRecordFn>(0x0056ecc0u)(
        static_cast<unsigned char*>(shell) + 0x414, screen->currentRival->key);
    PublishLogo(screen, record, 0x3e01ad1du, false);
    PublishLogo(screen, record, 0xb05dd708u, true);
}
void BlacklistRollScreen::PublishEventDescription(
    BlacklistRollScreen* incoming, nfs::race::RaceParameters* event) {
    BlacklistRollScreen* volatile screen = incoming;
    const char* volatile package = Package(screen);
    unsigned token = HashFor_56e010(static_cast<unsigned>(event->RaceType()));
    CodeAt<PublishWordFn>(0x00525220u)(package, 0xb5154998u, token);
    package = Package(screen);
    token = TokenFor_56e090(static_cast<unsigned>(event->RaceType()));
    unsigned named;
    const bool hasName = PublishTokenNamePacket(package, event, token, &named);
    if (hasName) {
        CodeAt<PublishWordFn>(0x00525220u)(Package(screen), 0xb5154999u, named);
    } else {
        package = Package(screen);
        const char* const id = event->EventID();
        ::nfs::frontend::FormatPackageText(package, 0xb5154999u, id);
    }
    void* const currentShell = Field<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
    const unsigned unit = ::nfs::frontend::FindOrFallback(
        Field<unsigned char>(currentShell, 0x3b) == 1 ? 0x8569a26au : 0x867dcfd9u);
    PublishLength(screen, event, unit);
}
void BlacklistRollScreen::PublishRaceRules(
    BlacklistRollScreen* incoming, nfs::race::RaceParameters* event) {
    BlacklistRollScreen* volatile screen = incoming;
    const int kind = event->RaceType();
    if (kind == 1 || kind == 3) {
        ::nfs::frontend::FormatPackageText(Package(screen), 0xb515499bu,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), static_cast<unsigned>(screen->settings.laps));
    } else {
        ::nfs::frontend::FormatPackageText(Package(screen), 0xb515499bu,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089C320, 8)));
    }
    ::nfs::frontend::FormatPackageText(Package(screen), 0xb515499cu,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), static_cast<unsigned>(screen->settings.opponents));
    unsigned board = 0;
    switch (screen->settings.traffic) {
        case 0: board = 0x8cdc3937u; break;
        case 1: board = 0x73c615a3u; break;
        case 2: board = 0xa2cca838u; break;
        case 3: board = 0x61d1c5a5u; break;
    }
    if (event->RaceType() == 0 || event->RaceType() == 2) board = 0x7f2f7ad6u;
    CodeAt<PublishWordFn>(0x00525220u)(Package(screen), 0xb515499du, board);
    unsigned mode = 0;
    switch (screen->settings.mode) {
        case 0: mode = 0x61973e01u; break;
        case 1: mode = 0x3747f6d0u; break;
        case 2: mode = 0x6198e2eeu; break;
    }
    PublishModeFlag(screen, mode);
    PublishRivalPerformance(screen);
}
void NFS_THISCALL BlacklistRollScreen::PublishFields(BlacklistRollScreen* incoming) {
    BlacklistRollScreen* volatile screen = incoming;
    PublishRivalLogos(screen);
    auto* const event = reinterpret_cast<nfs::race::RaceParameters*>(screen->currentRace->key);
    PublishEventDescription(screen, event);
    PublishRaceRules(screen, event);
}
void BlacklistRollScreen::PrintRivalName(BlacklistRollScreen* incoming, nfs::attrib::CollectionHandle* frontend) {
    BlacklistRollScreen* volatile screen = incoming;
    const int standing = Field<unsigned char>(reinterpret_cast<void*>(frontend->base), 0x59);
    const int total = Field<unsigned char>(Field<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10), 0xb0);
    if (standing >= total) return;
    char text[0x80];
    const unsigned shown = static_cast<unsigned>(standing) + 1u;
    FormatNamePacket(screen, text, shown);
    PrintNamePacket(screen, text, shown);
}
void BlacklistRollScreen::BindSliders(BlacklistRollScreen* incoming) {
    BlacklistRollScreen* volatile screen = incoming;
    BindSliderPacket(screen, &screen->sliders[0], reinterpret_cast<const char*>(NFS_AT(rdata_0089B310)), 1);
    BindSliderPacket(screen, &screen->sliders[1], reinterpret_cast<const char*>(NFS_AT(rdata_0089B304)), 0);
    BindSliderPacket(screen, &screen->sliders[2], reinterpret_cast<const char*>(NFS_AT(rdata_0089B2F8)), 0);
}

// The kind-1 pair remains pending across joined-name and string-presence callbacks.
bool BlacklistRollScreen::PublishTokenNamePacket(const char*, nfs::race::RaceParameters*, unsigned, unsigned*) {
    asm volatile(ROLL_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
        ROLL_PUSH("%%ebx") ".cfi_offset 3, -12\n\t"
        "movl 16(%%esp), %%esi\n\t"
        ROLL_PUSH("20(%%esp)") ROLL_PUSH("$0x2521e5eb") ROLL_PUSH("20(%%esp)")
        "call %P[select]\n\t" ROLL_ADD("8") ROLL_PUSH("%%eax") "call %P[store]\n\t"
        ROLL_PUSH("%%esi") ROLL_PUSH("%[prefix]") "call %P[join]\n\tmovl %%eax, %%ebx\n\t"
        ROLL_PUSH("%%ebx") "call %P[has]\n\t" ROLL_ADD("20")
        "movl 24(%%esp), %%edx\n\tmovl %%ebx, (%%edx)\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [select] "i"(&SelectNodeOfKind1_5251a0), [store] "i"(&SetField24_515b90),
            [join] "i"(&::nfs::frontend::language::EventTextKey), [has] "i"(&HasString_56bc00),
            [prefix] "i"(NFS_AT(rdata_0089D7C4)) : "memory");
}
void BlacklistRollScreen::PublishModeFlag(BlacklistRollScreen*, unsigned) {
    asm volatile(ROLL_PUSH("%%esi") ".cfi_offset 6, -8\n\tmovl 8(%%esp), %%esi\n\t"
        ROLL_PUSH("12(%%esp)") ROLL_PUSH("$0xb515499e") ROLL_PUSH("16(%%esi)")
        "call " NFS_ASM_CODE(5394976) "\n\t"
        "movb 0x4f(%%esi), %%al\n\tnegb %%al\n\tsbbl %%eax, %%eax\n\t"
        "andl $0xd09b4042, %%eax\n\taddl $0x70dfe5c2, %%eax\n\t"
        ROLL_PUSH("%%eax") ROLL_PUSH("$0xb515499e") ROLL_PUSH("16(%%esi)")
        "call " NFS_ASM_CODE(5394976) "\n\t" ROLL_ADD("24")
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}

void BlacklistRollScreen::BindFrontendHandle(nfs::attrib::CollectionHandle*, void*, unsigned) {
    asm volatile(ROLL_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
        "movl 8(%%esp), %%esi\n\tmovl 12(%%esp), %%ecx\n\tmovl 16(%%esp), %%eax\n\t"
        ROLL_PUSH("$0") ROLL_PUSH("$0") ROLL_PUSH("%%eax")
        "call " NFS_ASM_CODE(5696704) "\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl 4(%%eax), %%eax\n\t" ROLL_PUSH("%%eax") "movl %%esi, %%ecx\n\t"
        "call " NFS_ASM_CODE(5366176) "\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}

// Only these measured callback packets need physical stack storage.
void BlacklistRollScreen::PublishIntoKind1(const char*, unsigned, unsigned) {
    asm volatile(ROLL_PUSH("12(%%esp)") ROLL_PUSH("12(%%esp)") ROLL_PUSH("12(%%esp)")
        "call %P[select]\n\t" ROLL_ADD("8") ROLL_PUSH("%%eax")
        "call %P[store]\n\t" ROLL_ADD("8") "ret"
        : : [select] "i"(&SelectNodeOfKind1_5251a0), [store] "i"(&SetField24_515b90) : "memory");
}
void BlacklistRollScreen::UpgradeVehicle(nfs::attrib::CollectionHandle*) {
    asm volatile(ROLL_PUSH("%%esi") ".cfi_offset 6, -8\n\tmovl 8(%%esp), %%esi\n\t"
        ROLL_PUSH("$6") ROLL_PUSH("%%esi") "call %P[max]\n\t"
        ROLL_PUSH("%%eax") ROLL_PUSH("$6") ROLL_PUSH("%%esi")
        "call %P[set]\n\t" ROLL_ADD("20")
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [max] "i"(&nfs::attrib::JunkmanSlotOperations::ReadMaxLevel),
            [set] "i"(&nfs::attrib::Physics_Upgrades_SetLevel) : "memory");
}
void BlacklistRollScreen::PublishLength(BlacklistRollScreen*, nfs::race::RaceParameters*, unsigned) {
    asm volatile(ROLL_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
        ROLL_PUSH("%%edi") ".cfi_offset 7, -12\n\t"
        "movl 12(%%esp), %%eax\n\tmovl 16(%%eax), %%esi\n\tmovl 16(%%esp), %%ecx\n\t"
        ROLL_PUSH("20(%%esp)") "call " NFS_ASM_CODE(6273104) "\n\t"
        "fmuls %[factor]\n\tsubl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\tfstpl (%%esp)\n\t"
        ROLL_PUSH("%[format]") ROLL_PUSH("$0xb515499a") ROLL_PUSH("%%esi")
        "call " NFS_ASM_CODE(5395152) "\n\t" ROLL_ADD("24")
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [factor] "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloat0p001))),
            [format] "i"(NFS_AT(rdata_0089DCBC)) : "memory");
}
void BlacklistRollScreen::BindSliderPacket(BlacklistRollScreen*, Slider*, const char*, unsigned) {
    asm volatile(ROLL_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
        "movl 8(%%esp), %%esi\n\tmovl 12(%%esp), %%ecx\n\tmovl (%%ecx), %%edx\n\t"
        "movl 16(%%esi), %%eax\n\t"
        ROLL_PUSH("$0x43200000") ROLL_PUSH("$0") ROLL_PUSH("$0") ROLL_PUSH("$0")
        ROLL_PUSH("$0x3f800000") ROLL_PUSH("$0") ROLL_PUSH("40(%%esp)") ROLL_PUSH("%%eax")
        "cmpl $0, 52(%%esp)\n\tje 1f\n\tmovb $0, 0x50(%%esi)\n\t1:\n\t"
        "call *40(%%edx)\n\t.cfi_adjust_cfa_offset -32\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
void BlacklistRollScreen::FormatNamePacket(BlacklistRollScreen*, char*, unsigned) {
    asm volatile(ROLL_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
        ROLL_PUSH("%%ebx") ".cfi_offset 3, -12\n\t"
        "movl 16(%%esp), %%esi\n\tmovl 20(%%esp), %%ebx\n\tmovl 12(%%esp), %%eax\n\t"
        ROLL_PUSH("$1") ROLL_PUSH("$0x5079c8f8") ROLL_PUSH("$0xfe8fdbf7") ROLL_PUSH("16(%%eax)")
        "call %P[select]\n\t"
        ROLL_PUSH("%%ebx") ROLL_PUSH("%[format]") ROLL_PUSH("$0x80") ROLL_PUSH("%%esi")
        "call %P[formatfn]\n\t" ROLL_ADD("32")
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [select] "i"(&SelectChildByKey_524920), [formatfn] "i"(&nfs::str::FormatIgnoringSize),
            [format] "i"(NFS_AT(rdata_008B75C4)) : "memory");
}
void BlacklistRollScreen::PrintNamePacket(BlacklistRollScreen*, const char*, unsigned) {
    asm volatile(ROLL_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
        "movl 8(%%esp), %%eax\n\tmovl 16(%%eax), %%esi\n\t"
        ROLL_PUSH("16(%%esp)") ROLL_PUSH("16(%%esp)")
        "call %P[hash]\n\t" ROLL_PUSH("%%eax") "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t" ROLL_ADD("8")
        ROLL_PUSH("%%eax") ROLL_PUSH("$0x4ef2a115") "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t" ROLL_ADD("4")
        ROLL_PUSH("%%eax") ROLL_PUSH("$0xfe8fdbf7") ROLL_PUSH("%%esi")
        "call " NFS_ASM_CODE(5395152) "\n\t" ROLL_ADD("20")
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [hash] "i"(&nfs::str::HashUpperUnsigned) : "memory");
}

void BlacklistRollScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.block = ::nfs::memory::runtime::Allocate(0x12cu);
    state.armed = true;
    void* const block = state.block;
    if (block != nullptr) state.result = Initialize(block, reinterpret_cast<void*>(*state.setupCell));
    state.armed = false;
}
void BlacklistRollScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (!state.armed) return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}
BlacklistRollScreen* BlacklistRollScreen::CreateArguments(const volatile unsigned* cell) {
    Creation state{cell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
BlacklistRollScreen* BlacklistRollScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" ROLL_PUSH("%%eax")
        "call %P[entry]\n\t" ROLL_ADD("4") "ret"
        : : [entry] "i"(&CreateArguments) : "memory");
}
BlacklistRollScreen* BlacklistRollScreen::DeleteArguments(BlacklistRollScreen* screen,
                                                        const volatile unsigned char* cell) {
    BlacklistRollScreen* volatile held = screen;
    Destroy(held);
    if ((*cell & 1u) != 0) CodeAt<void(void*)>(0x00652b00u)(held);
    return held;
}
BlacklistRollScreen* NFS_THISCALL BlacklistRollScreen::Delete(BlacklistRollScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" ROLL_PUSH("%%eax") ROLL_PUSH("%%ecx")
        "call %P[entry]\n\t" ROLL_ADD("8") "ret $4"
        : : [entry] "i"(&DeleteArguments) : "memory");
}

__attribute__((naked, noipa)) void* NFS_THISCALL Construct_7bf270(void*, void*) {
    asm volatile("jmp %P0" : : "i"(&BlacklistRollScreen::Initialize) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL Destroy_7bf3c0(void*) {
    asm volatile("jmp %P0" : : "i"(&BlacklistRollScreen::Destroy) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL DispatchRivalRollMessage_7b4580(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("jmp %P0" : : "i"(&BlacklistRollScreen::Notify) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL PublishEventFields_7b42b0(void*) {
    asm volatile("jmp %P0" : : "i"(&BlacklistRollScreen::PublishFields) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x007bf270, nfs::frontend::Construct_7bf270);
NFS_DIAGNOSTIC_CODE(0x007bf270, nfs::frontend::Construct_7bf270);
NFS_BIND_CODE(0x007bf3c0, nfs::frontend::Destroy_7bf3c0);
NFS_DIAGNOSTIC_CODE(0x007bf3c0, nfs::frontend::Destroy_7bf3c0);
NFS_BIND_CODE(0x007b4580, nfs::frontend::DispatchRivalRollMessage_7b4580);
NFS_DIAGNOSTIC_CODE(0x007b4580, nfs::frontend::DispatchRivalRollMessage_7b4580);
NFS_BIND_CODE(0x007b42b0, nfs::frontend::PublishEventFields_7b42b0);
NFS_DIAGNOSTIC_CODE(0x007b42b0, nfs::frontend::PublishEventFields_7b42b0);
NFS_BIND_CODE(0x007bf3a0, nfs::frontend::BlacklistRollScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x007bf3a0, nfs::frontend::BlacklistRollScreen::Delete);
NFS_BIND_CODE(0x00570ae0, nfs::frontend::BlacklistRollScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00570ae0, nfs::frontend::BlacklistRollScreen::Create);

#undef ROLL_PUSH
#undef ROLL_ADD
