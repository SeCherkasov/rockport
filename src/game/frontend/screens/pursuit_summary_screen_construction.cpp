#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/cinematic_storage.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/frontend/language/package_text.h"
#include "game/race/infractions/infraction_tracker.h"
#include "game/frontend/screens/pursuit_summary_screen.h"
#include "game/frontend/language/language_services.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}


}  // namespace

// 0x0058D340, 576 bytes. Constructor: MenuScreen::MenuScreen (0x00586290,
// thiscall, `ret 0x4`) with the argument, vtable 0x008A0EE4. When the
// object at 0x009885C8 exists, its slot +0x24 (thiscall, no words) is
// asked; an answer other than 1 asks it again (the holder reread, no null
// check) and on a zero answer sets FEngSetLanguageHash (0x00525220, cdecl)
// of 0xF1ED545A to 0x626AC047 in the package at +0x10.
//
// On 1 the text hash is picked from the pursuit counters: 0x626AC042 when
// 0x0091D3EC > 1 and 0x0091D3E8 <= 1, 0x626AC045 when both are > 1 (the
// original folds this into setle/dec/and 3), else 0x626AC044 when
// 0x0091D3E4 > 1, else 0x626AC046 when the int at 0x0091D3F0 is strictly
// greater than the float at 0x00896D28 (`test ah,0x41; jne` keeps 0x...43
// on NaN), else 0x626AC043. The time (float 0x0091D3DC * 0x00893718 +
// 0x008933D4, wide, truncated by _ftol) is printed by Timer::PrintToString
// (0x006547A0, thiscall, `ret 0x8`, buffer and 0; the timer word lives in
// the argument slot) into a 0x20-byte buffer; then FEPrintf (0x005252D0,
// cdecl, variadic) writes object 0xF1ED545A of the package with the
// localized format (jump table 0x0058D580):
//   ...42: 0x0091D3E0, 0x0091D3E4, 0x0091D3EC, 0x0091D3F0, the time;
//   ...43: the time, infractions;
//   ...44: the time, 0x0091D3E0, 0x0091D3E4, infractions;
//   ...45: the time, 0x0091D3E8, 0x0091D3EC, infractions;
//   ...46: the time, 0x0091D3F0, infractions.
// Infractions come from GInfractionManager::GetNumInfractions (0x005DE330,
// thiscall on the object at 0x0091E014, no words), called after the
// package pointer is read. The EH frame only unwinds the base. thiscall,
// one stack word, `ret 0x4`, answers this.
using Base58d340Fn = void NFS_THISCALL(void* self, void* data);
using Ask58d340Fn = int NFS_THISCALL(void* object);
using Language58d340Fn = void(const char* package, unsigned object,
                              unsigned hash);
using Print58d340Fn = void NFS_THISCALL(int* timer, char* text, int flags);
using Printf58d340Fn = int (const char* package, unsigned object,
                            const char* format, ...);
using Count58d340Fn = int NFS_THISCALL(void* manager);

struct PursuitSummaryScreen::Initialization {
    PursuitSummaryScreen* self;
    void* source;
    using TimerCell = int __attribute__((may_alias));
    TimerCell* timer;
    volatile bool armed;
    char text[0x20];

    static void Populate(Initialization& state) {
        PursuitSummaryScreen* const obj = state.self;
        void* const source = state.source;
        char* const text = state.text;
        if (source == nullptr) {
            return;
        }
        if (Slot<Ask58d340Fn>(source, 0x24)(source) != 1) {
            void* const again = Global<void*>(::nfs::sim::CinematicDirectorAddress());
            if (Slot<Ask58d340Fn>(again, 0x24)(again) == 0) {
                ::nfs::frontend::language::SetObjectTextKey(
                    const_cast<char*>(obj->base.packageName), 0xf1ed545au, 0x626ac047u);
            }
            return;
        }
        unsigned hash = 0x626ac043u;
        if (CurrentPursuitData().roadblocksDodged > 1) {
            hash = CurrentPursuitData().spikeStripsDodged <= 1 ? 0x626ac042u : 0x626ac045u;
        } else if (CurrentPursuitData().immobilizedPoliceVehicles > 1) {
            hash = 0x626ac044u;
        } else if (static_cast<long double>(CurrentPursuitData().costToState) >
                   static_cast<long double>(NFS_OBJ(sharedFloat10000))) {
            hash = 0x626ac046u;
        }
        *state.timer = ::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(CurrentPursuitData().duration) *
                NFS_OBJ(sharedFloat4000) +
            NFS_OBJ(sharedGeneralHalf));
        ::nfs::CodeAt<Print58d340Fn>(0x006547a0u)(state.timer, text, 0);
        switch (hash - 0x626ac042u) {
        case 0: {
            const int first = CurrentPursuitData().damagedPoliceVehicles;
            const int second = CurrentPursuitData().immobilizedPoliceVehicles;
            const int third = CurrentPursuitData().roadblocksDodged;
            const int fourth = CurrentPursuitData().costToState;
            const char* const format =
                ::nfs::frontend::language::LookupText(hash);
            ::nfs::frontend::FormatPackageText(obj->base.packageName,
                                                0xf1ed545au, format, first,
                                                second, third, fourth, text);
            break;
        }
        case 1: {
            const char* const package = obj->base.packageName;
            const int count =
                race::InfractionTracker::Current()->CountKinds();
            const char* const format =
                ::nfs::frontend::language::LookupText(hash);
            ::nfs::frontend::FormatPackageText(package, 0xf1ed545au, format,
                                                text, count);
            break;
        }
        case 2: {
            const char* const package = obj->base.packageName;
            const int count =
                race::InfractionTracker::Current()->CountKinds();
            const int first = CurrentPursuitData().damagedPoliceVehicles;
            const int second = CurrentPursuitData().immobilizedPoliceVehicles;
            const char* const format =
                ::nfs::frontend::language::LookupText(hash);
            ::nfs::frontend::FormatPackageText(package, 0xf1ed545au, format,
                                                text, first, second, count);
            break;
        }
        case 3: {
            const char* const package = obj->base.packageName;
            const int count =
                race::InfractionTracker::Current()->CountKinds();
            const int first = CurrentPursuitData().spikeStripsDodged;
            const int second = CurrentPursuitData().roadblocksDodged;
            const char* const format =
                ::nfs::frontend::language::LookupText(hash);
            ::nfs::frontend::FormatPackageText(package, 0xf1ed545au, format,
                                                text, first, second, count);
            break;
        }
        case 4: {
            const char* const package = obj->base.packageName;
            const int count =
                race::InfractionTracker::Current()->CountKinds();
            const int first = CurrentPursuitData().costToState;
            const char* const format =
                ::nfs::frontend::language::LookupText(hash);
            ::nfs::frontend::FormatPackageText(package, 0xf1ed545au, format,
                                                text, first, count);
            break;
        }
        default:
            break;
        }
    }
    static void Run(void* payload) {
        auto& state = *static_cast<Initialization*>(payload);
        Populate(state);
        state.armed = false;
    }
    static void Unwind(void* payload) {
        auto& state = *static_cast<Initialization*>(payload);
        if (state.armed) {
            state.armed = false;
            state.self->base.Destroy();
        }
    }
};

PursuitSummaryScreen* NFS_THISCALL PursuitSummaryScreen::Construct(
    PursuitSummaryScreen* self, void* data) {
    CodeAt<Base58d340Fn>(0x00586290u)(self, data);
    static_cast<volatile PursuitSummaryScreen*>(self)->base.table = NFS_AT(rdata_008A0ECC, 0x18);
    void* const source = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    // The original reuses its incoming S4 as Timer::PrintToString's receiver.
    // Keep both that cell and the text buffer in this public frame through unwind.
    Initialization state;
    state.self = self;
    state.source = source;
    state.timer = reinterpret_cast<Initialization::TimerCell*>(&data);
    state.armed = true;
    platform::RunWithRuntimeCleanup(Initialization::Run, Initialization::Unwind, &state);
    return self;
}

struct PursuitSummaryScreen::Creation {
    void* const volatile* setup;
    PursuitSummaryScreen* volatile allocation;
    volatile bool armed;
    PursuitSummaryScreen* result;

    static void AllocateAndConstruct(void* payload) {
        auto& creation = *static_cast<Creation*>(payload);
        auto* const storage = static_cast<PursuitSummaryScreen*>(
            memory::runtime::Allocate(0x2c));
        creation.allocation = storage;
        creation.armed = true;
        if (storage != nullptr) {
            void* const setup = *creation.setup;
            creation.result = PursuitSummaryScreen::Construct(storage, setup);
        }
        creation.armed = false;
    }

    static void ReleaseUnfinished(void* payload) {
        auto& creation = *static_cast<Creation*>(payload);
        if (creation.armed) {
            creation.armed = false;
            memory::runtime::Release(creation.allocation);
        }
    }
};

PursuitSummaryScreen* PursuitSummaryScreen::CreateBorrowed(void* const volatile* setup) {
    Creation creation{setup, nullptr, false, nullptr};
    platform::RunWithRuntimeCleanup(
        Creation::AllocateAndConstruct, Creation::ReleaseUnfinished, &creation);
    return creation.result;
}

// Native cdecl1/full pointer; verify the actual incoming S4 address in the build.
PursuitSummaryScreen* PursuitSummaryScreen::Create(void* setup) {
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058d340, nfs::frontend::PursuitSummaryScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x0058d340, nfs::frontend::PursuitSummaryScreen::Construct);

NFS_BIND_CODE(0x00591c70, nfs::frontend::PursuitSummaryScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00591c70, nfs::frontend::PursuitSummaryScreen::Create);
