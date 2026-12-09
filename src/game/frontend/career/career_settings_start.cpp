#include "core/original_data/shared/text_tokens.h"
#include "game/runtime/flow/manager.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/legacy/eastereggs.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/race/database/race_database.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
unsigned NFS_THISCALL Reserve_576c50(void* self, void* first, void* second);
}  // namespace nfs::frontend
namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
}  // namespace nfs::memory
namespace nfs::str {
char* ToUpper(char* text);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// Whole career start 5A3950; typed owner and staged state transitions.
namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x006530A0: thiscall, `ret 0x4`, the answer in al. Replaced by
// nfs::shape4::ForwardWithConst<0x653050u, 0x0u>, hence CodeAt.
using AsksFn = unsigned char NFS_THISCALL(void* self, unsigned value);

// 0x005AF1C0: bStringHash of an upper-cased name. cdecl, one word. Replaced by
// nfs::str::HashUpperUnsigned, hence CodeAt.
using HashUpperFn = unsigned(const char* text);

// 0x004519D0: the plain string hash. cdecl, one word. Replaced by
// nfs::HashString, hence CodeAt.
using HashFn = unsigned(const char* text);

// 0x006596E0 and 0x00666FE0: thiscall, nothing on the stack, bare `ret`.
// Replaced by two nfs::shape24::ResetToTwoConstants instantiations, hence
// CodeAt.
using ResetFn = void NFS_THISCALL(void* self);

}  // namespace

void CareerSettings::PrepareCareer(CareerSettings* career_settings) {
    ResetMessages(career_settings);

    career_settings->field_0 =
        FEPlayerCarDB::DefaultCarKey();

    GenerateCaseFileName(career_settings);
    // The StartCareer-only suffix follows the completed name callbacks.
    typedef unsigned FlagsWord __attribute__((may_alias));
    volatile FlagsWord& flags = *reinterpret_cast<volatile FlagsWord*>(&career_settings->field_4);
    flags = flags | 1u;
    ClaimSpecialStartRows(career_settings);
    EnsureDemoMarker(career_settings);
}

void NFS_THISCALL CareerSettings::GenerateCaseFileName(CareerSettings* settings) {
    const unsigned number = ::nfs::math::RandomBelow(0x19b3u) + 0x42du;
    typedef unsigned Word __attribute__((may_alias));
    // The callback can replace the current database or its profile.
    const unsigned database = *reinterpret_cast<volatile Word*>(NFS_AT(bss_0091CF90));
    const unsigned profile = *reinterpret_cast<volatile Word*>(database + 0x10u);
    char* const name = reinterpret_cast<char*>(reinterpret_cast<unsigned>(settings) + 0x26cu);
    ::nfs::memory::Format_4647e0(
        name, 0xd, reinterpret_cast<const char*>(NFS_AT(rdata_008A1058)), number,
        reinterpret_cast<const char*>(profile));
    ::nfs::str::ToUpper(name);
}

void CareerSettings::ClaimSpecialStartRows(CareerSettings* career_settings) {
    if (NFS_OBJ(bss_00926125) != 0u &&
        NFS_OBJ(bss_00926126) != 0u) {
        career_settings->field_8 = 0x0fu;

        void* const table =
            static_cast<unsigned char*>(
                At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10)) +
            0x414;
        // Both rows are claimed and both answers are stored; the first store
        // is dead in the original too.
        career_settings->field_0 = At<unsigned>(
            FEPlayerCarDB::CreateCareerCar(
                static_cast<FEPlayerCarDB*>(table), 0x2cf385b2u),
            0x00);
        career_settings->field_0 = At<unsigned>(
            FEPlayerCarDB::CreateCareerCar(
                static_cast<FEPlayerCarDB*>(table), 0x03a94520u),
            0x00);
    }

}

void NFS_THISCALL CareerSettings::EnsureDemoMarker(CareerSettings* settings) {
    typedef unsigned FlagsWord __attribute__((may_alias));
    volatile FlagsWord& flags = *reinterpret_cast<volatile FlagsWord*>(&settings->field_4);
    if ((flags & 0x20000u) != 0) {
        return;
    }
    const unsigned char fits = ::nfs::CodeAt<AsksFn>(0x006530a0u)(
        CurrentEasterEggs(), 5u);
    if (fits == 0) {
        return;
    }
    ::nfs::frontend::Reserve_576c50(
        &::nfs::frontend::CareerMarkerRecords(), reinterpret_cast<void*>(2u), nullptr);
    // Reservation callbacks can change other flags; merge into the fresh word.
    flags = flags | 0x20000u;
}

void CareerSettings::ContinueCareer(CareerSettings* career_settings) {
    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) = 0u;
    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) =
        At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) | 1u;

    if (NFS_OBJ(bss_00926126) != 0u) {
        ::nfs::frontend::FEManager::Current()->SetGarageType(2);
        At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) =
            At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) & 0xfffffeffu;
        if (NFS_OBJ(bss_00926125) != 0u) {
            career_settings->field_8 = 0x0fu;
        }
        return;
    }

    BeginFirstRace();
}

void CareerSettings::BeginFirstRace() {
    const unsigned start = ::nfs::Named<HashUpperFn>(&::nfs::str::HashUpperUnsigned)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1044)));
    At<unsigned>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0xa8) = start;

    void* const context = NFS_OBJ(bss_0091CF90, .field_00);
    At<unsigned>(context, 0x2c + At<unsigned>(context, 0x18) * 0x18u) = start;

    void* const sessions = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());

    ClearPendingTransition();

    const unsigned version = ::nfs::Named<HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(version16p1p0Token)));

    void* const handle = reinterpret_cast<::nfs::race::RaceDatabase*>(sessions)->FindByEventHash(__builtin_bit_cast(unsigned, reinterpret_cast<void*>(version)));
    void* const session = ::nfs::race::RaceDatabase::CreateCustomRace(reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())), reinterpret_cast<::nfs::race::RaceParameters*>(handle));
    reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->SelectCurrentRace(reinterpret_cast<::nfs::race::RaceParameters*>(session), 2);
    ::nfs::race::RaceDatabase::RetireCustomRace(reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())), session);

    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3) {
        ::nfs::CodeAt<ResetFn>(0x006596e0u)(
            reinterpret_cast<void*>(NFS_AT(publishedGameFlow)));
    } else {
        ::nfs::CodeAt<ResetFn>(0x00666fe0u)(
            reinterpret_cast<void*>(NFS_AT(publishedGameFlow)));
    }
}

void CareerSettings::ClearPendingTransition() {
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().package)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().secondWord)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().firstWord)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_10)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_14)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_18)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_24)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_28)) = 0u;
    Global<unsigned char>(NFS_ADDR(::nfs::frontend::MainMenuTransition::AcceptedProfile())) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().previousMode)) = 0u;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_20)) = 0u;

}

// The native gate at 5A3A1F reads the original argument byte after all
// preparation callbacks. Keep that cell borrowed rather than snapshot it.
void __attribute__((noipa, force_align_arg_pointer))
CareerSettings::StartCareerArguments(CareerSettings* settings,
                                    const volatile char* proceed) {
    PrepareCareer(settings);
    if (*proceed == 0) {
        return;
    }
    ContinueCareer(settings);
}

// Only the original argument cell is borrowed. Private helper/saved-register
// homes are not claimed to reproduce the native frame numerically.
void __attribute__((naked, noipa)) NFS_THISCALL
CareerSettings::StartCareer(CareerSettings*, char) {
    asm volatile(
        "lea 4(%%esp),%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : "i"(&CareerSettings::StartCareerArguments) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a3950, nfs::frontend::CareerSettings::StartCareer);
NFS_DIAGNOSTIC_CODE(0x005a3950, nfs::frontend::CareerSettings::StartCareer);

NFS_BIND_CODE(0x0057f770, nfs::frontend::CareerSettings::GenerateCaseFileName);
NFS_DIAGNOSTIC_CODE(0x0057f770, nfs::frontend::CareerSettings::GenerateCaseFileName);

NFS_BIND_CODE(0x0057f530, nfs::frontend::CareerSettings::EnsureDemoMarker);
NFS_DIAGNOSTIC_CODE(0x0057f530, nfs::frontend::CareerSettings::EnsureDemoMarker);
