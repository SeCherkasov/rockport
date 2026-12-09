#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/dday_time_lapse_screen.h"
#include "core/hook.h"
#include <bit>
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend { void PublishField_515c00(void*, unsigned); }
namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::init { void* NFS_THISCALL Construct_621e80(void*, unsigned); }

namespace nfs::frontend {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
}  // namespace

// 0x0058E820, 158 bytes. D-Day time-lapse screen constructor: the base
// (0x586290) with the argument, the table 0x8A17B0, the day from the
// argument's +0x8 at +0x30, the string 0xB769701E of the package +0x10
// (0x5251e0) at +0x2C, whose language hash becomes that of
// "DDAY_TIMELAPSE_%d" with the day plus one (0x573140, 0x515c00); then a
// 0xC-byte event (0x627400) fades the screen off with 0x14035FB
// (0x621e80). Answers self. Thiscall, one stack word, `ret 0x4`.
struct DdayTimeLapseScreen::Initialization {
    DdayTimeLapseScreen* self;
    const char* package;
    void* volatile* eventCell;
    volatile bool baseArmed;
    volatile bool eventArmed;

    static void Populate(void* payload) {
        auto& state = *static_cast<Initialization*>(payload);
        auto* const obj = static_cast<volatile DdayTimeLapseScreen*>(state.self);
        using HashFn = unsigned(const char*, ...);
        using LanguageFn = void(void*, unsigned);
        using FadeFn = void* NFS_THISCALL(void*, unsigned);
        void* const widget = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(state.package), 0xb769701eu, FEObjectKind::Text);
        // Native INC captures day before publishing the returned widget.
        const int nextDay = std::bit_cast<int>(static_cast<unsigned>(obj->field_30) + 1u);
        obj->field_2c = widget;
        const unsigned hash = ::nfs::Named<HashFn>(&::nfs::str::HashFormatted)(
            ImageText(NFS_AT(rdata_008A179C)), nextDay);
        ::nfs::Named<LanguageFn>(&::nfs::frontend::PublishField_515c00)(obj->field_2c, hash);
        void* const event = memory::BumpAllocate(0xc);
        // Native state1 owns the allocation stored in the ORIGINAL incoming S4.
        *state.eventCell = event;
        state.eventArmed = true;
        if (event != nullptr) {
            ::nfs::Named<FadeFn>(&::nfs::init::Construct_621e80)(event, 0x014035fbu);
        }
        state.eventArmed = false;
        state.baseArmed = false;
    }
    static void UnwindOne(void* payload) {
        auto& state = *static_cast<Initialization*>(payload);
        if (state.eventArmed) {
            // Retire state1 before its action; state0 remains protected below.
            state.eventArmed = false;
            CodeAt<void(void*, unsigned)>(0x00627420u)(*state.eventCell, 0xc);
        } else if (state.baseArmed) {
            state.baseArmed = false;
            state.self->base.Destroy();
        }
    }
    static void Unwind(void* payload) {
        auto& state = *static_cast<Initialization*>(payload);
        if (state.eventArmed || state.baseArmed) {
            // A throwing event action still unwinds the lower base credit.
            platform::RunWithRuntimeCleanup(UnwindOne, Unwind, payload);
        }
    }
};

DdayTimeLapseScreen* NFS_THISCALL DdayTimeLapseScreen::Construct(
    DdayTimeLapseScreen* self, void* argument) {
    using BaseFn = void NFS_THISCALL(void*, void*);
    void* const setup = argument;
    CodeAt<BaseFn>(0x00586290u)(self, setup);
    auto* const obj = static_cast<volatile DdayTimeLapseScreen*>(self);
    obj->base.table = NFS_AT(rdata_008A179C, 0x14);
    obj->field_30 = At<int>(setup, 0x8);
    const char* const package = obj->base.packageName;
    Initialization state{self, package, &argument, true, false};
    platform::RunWithRuntimeCleanup(Initialization::Populate, Initialization::Unwind, &state);
    return self;
}

struct DdayTimeLapseScreen::Creation {
    void* const volatile* setup;
    DdayTimeLapseScreen* volatile allocation;
    volatile bool armed;
    DdayTimeLapseScreen* result;

    static void AllocateAndConstruct(void* payload) {
        auto& creation = *static_cast<Creation*>(payload);
        auto* const storage = static_cast<DdayTimeLapseScreen*>(
            memory::runtime::Allocate(0x34));
        creation.allocation = storage;
        creation.armed = true;
        if (storage != nullptr) {
            void* const setup = *creation.setup;
            creation.result = DdayTimeLapseScreen::Construct(storage, setup);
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

DdayTimeLapseScreen* DdayTimeLapseScreen::CreateBorrowed(void* const volatile* setup) {
    Creation creation{setup, nullptr, false, nullptr};
    platform::RunWithRuntimeCleanup(
        Creation::AllocateAndConstruct, Creation::ReleaseUnfinished, &creation);
    return creation.result;
}

// Native cdecl1/full pointer; verify the actual incoming S4 address in the build.
DdayTimeLapseScreen* DdayTimeLapseScreen::Create(void* setup) {
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058e820, nfs::frontend::DdayTimeLapseScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x0058e820, nfs::frontend::DdayTimeLapseScreen::Construct);

NFS_BIND_CODE(0x00591c10, nfs::frontend::DdayTimeLapseScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00591c10, nfs::frontend::DdayTimeLapseScreen::Create);
