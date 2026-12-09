#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/message/events/event_record_storage.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/frontend/legacy/uirepsheetrival.h"
#include "game/frontend/career/rival_career_flow.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/unreferenced/objects.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL SettleScreenWidgets_551a20(void* self);
void Teardown_57eca0();
}
namespace nfs::init {
void* NFS_THISCALL Construct_621e80(void* self, unsigned value);
}
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}
namespace nfs::message {
unsigned* MFlowReadyForOutro__GetKind(unsigned* out);
}

// 0x00551790, 645 bytes, thiscall, `ret 0x10` -- `this` in ecx
// (`mov esi,ecx` at 0x005517B3) and four stack words, of which only the first
// is read (`mov eax,[esp+0x10]` at 0x0055179E, before the frame is opened).
// The body sits in vtable_0089D768[21] and answers two event keys; every
// other key falls straight through to the epilogue at 0x00551A02.
//
// The MSVC exception frame is not reproduced: `mov eax,fs:0x0;
// push 0xffffffff; push 0x87099c; push eax; mov fs:0x0,esp` at
// 0x00551790..0x005517A9, the state written into `[esp+0x20]` at each
// allocation (3, 0, 1, 2 and -1 after the object is handed on) and the unlink
// `mov ecx,[esp+0x18]; mov fs:0x0,ecx` in front of every `ret`. The module is
// built with -fno-exceptions and there is no unwinder beside it.
//
// The incoming argument slot is reused by MSVC as scratch -- `mov
// [esp+0x28],eax` after every allocation, and `mov [esp+0x2c],esp` at
// 0x005518A5 -- and nothing reads those words back except the one at
// 0x005518BD, which reads what 0x00511740 wrote into the same slot. That one
// is real and is kept; the rest are dead and are not written.
//
// Key 0x911AB364 (0x005517C6): refuse while `this+0x2d` is set. With
// `this+0x2e` set the answer is one 8-byte carrier stamped by 0x00625870 and
// dropped -- a failed allocation returns instead of skipping the stamp, which
// is the one place in this body where the two differ. Otherwise bit 17 of
// `[[0x0091CF90]+0x12c]` refuses, and what is left opens one of the two
// screens named in .rdata, picked by `this+0x2c`: the in-game overview takes
// a 1 where the safe-house one takes a 0 (0x0055183F against 0x0055185E).
//
// Key 0x406415E3 (0x00551876): with `this+0x2d` set, an 8-byte carrier
// stamped by 0x006242F0, then a 0x10-byte message whose first word is the key
// 0x00511740 interns for 'MFlowReadyForOutro' -- written into the same scratch
// slot the pointer was handed to and read back from it -- and 0x20D60DBF as
// the one stack word of 0x00654AF0 (0x005518B2, the word `push ecx` at
// 0x0055189E reserved and the callee's `ret 0x4` frees).
// With `this+0x2d` clear the answer forks on the same bit 17: set, a 0xC-byte
// carrier told `[[0x0091CF90]+0x10]+0xb0` less one, then the object at
// 0x0091CA48 with its `+0x4` cleared and run; clear, nothing at all unless
// `this+0x30` holds something, and then `this+0x2c` picks between handing
// that thing's 0x005FAB40 answer to the sink at 0x0091E00C and the three-step
// walk over 0x0091E004 that ends in the reset at 0x0057ECA0.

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

// 0x00627400: the bump allocator. One stack word, bare `ret` -- cdecl.
using AllocFn = void*(unsigned size);

// 0x00625870 and 0x006242F0: thiscall, no stack words, bare `ret`. Each
// stamps `+0x4` with 0x10 and `+0x0` with its own table.

// 0x00511740, MFlowReadyForOutro::_GetKind: cdecl, one stack word, bare
// `ret`. It writes the interned key through the pointer and answers it.
using GetKindFn = unsigned*(unsigned* out);

// 0x00654AF0: thiscall, one stack word, `ret 0x4`.
using PostFn = void NFS_THISCALL(void* message, unsigned key);

// 0x00525940: thiscall, four stack words, `ret 0x10`.
using OpenScreenFn = void NFS_THISCALL(void* shell, const char* document,
                                       int flag, int second, int third);

// 0x0062C2D0: thiscall, one stack word, `ret 0x4`.
using SetLevelFn = void NFS_THISCALL(void* carrier, unsigned level);


// 0x005FAB40: thiscall, no stack words, bare `ret`.

// 0x0057ECA0: no arguments, a tail jump into 0x006596E0 -- cdecl.
using ResetFn = void();

// The two documents named at 0x0055183A and 0x00551859, read out of the image
// rather than written again here: the screen opener parks the pointer it is
// handed in the game's own table at 0x0091CAE8
// (`mov DWORD PTR [eax*4+0x91cae8],edi` at 0x00525962), so a literal of ours
// would leave the address of our .rdata standing in it.
constexpr auto kInGameOverviewName = NFS_DATA_LOCATION(rdata_0089EB30);
constexpr auto kSafeHouseOverviewName = NFS_DATA_LOCATION(rdata_0089AF84);

inline const char* Literal(unsigned address) {
    return ::nfs::OpaqueAt<const char>(address);
}


}  // namespace

// 571380: protect the allocated block until Construct returns successfully.
// Native state0 releases storage with the original class-name and zero words;
// the constructor's full pointer reply is distinct from the held allocation.
struct uiRepSheetRival::Creation {
    uiRepSheetRival* allocation;
    void* data;
    uiRepSheetRival* result = nullptr;
    volatile bool allocationCredit = true;

    static void Build(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        state.result = Construct(state.allocation, state.data);
        asm volatile("" ::: "memory");
        state.allocationCredit = false;
    }

    static void Release(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            ::nfs::memory::runtime::Release(state.allocation);
        }
    }
};

__attribute__((force_align_arg_pointer))
uiRepSheetRival* uiRepSheetRival::Create(void* data) {
    auto* const object = static_cast<uiRepSheetRival*>(
        ::nfs::memory::runtime::Allocate(sizeof(uiRepSheetRival)));
    if (object == nullptr) {
        return nullptr;
    }
    Creation state{object, data};
    ::nfs::platform::RunWithRuntimeCleanup(Creation::Build, Creation::Release, &state);
    return state.result;
}

// 0x00561260: the 0x80-byte rival screen owns its embedded +0x48 streamer.
// The base constructor and arena carriers retain their established boundaries.
using BaseCtorFn = void NFS_THISCALL(void*, void*);
using FadeCtorFn = void* NFS_THISCALL(void*, unsigned);
using SettleFn = void NFS_THISCALL(void*);

__attribute__((force_align_arg_pointer))
uiRepSheetRival* NFS_THISCALL uiRepSheetRival::Construct(
    uiRepSheetRival* self, void* data) {
    ::nfs::CodeAt<BaseCtorFn>(0x00586290u)(self, data);
    self->base.table = NFS_AT(rdata_0089D768, 0x50);
    self->InitializeContent(data);
    QueueFade();
    self->PublishMode(data);
    return self;
}

void uiRepSheetRival::InitializeContent(void* data) {
    const unsigned char flag = At<unsigned>(data, 0x8) != 0 ? 1 : 0;
    field_2c = flag;
    field_30 = nullptr;
    streamer.Initialize(At<void*>(data, 0), flag);

}

void uiRepSheetRival::QueueFade() {
    void* const event = ::nfs::Named<AllocFn>(&::nfs::memory::BumpAllocate)(0xc);
    if (event != nullptr) {
        ::nfs::Named<FadeCtorFn>(&::nfs::init::Construct_621e80)(event, 0x0161a918u);
    }

}

void uiRepSheetRival::PublishMode(void* data) {
    field_2d = 0;
    field_2e = 0;
    if (field_2c != 0) {
        field_2d = At<unsigned>(data, 0x8) == 2 ? 1 : 0;
        field_2e = At<unsigned>(data, 0x8) == 3 ? 1 : 0;
    }
    ::nfs::Named<SettleFn>(&::nfs::frontend::SettleScreenWidgets_551a20)(this);

}

__attribute__((force_align_arg_pointer))
void NFS_THISCALL uiRepSheetRival::Notify(
    uiRepSheetRival* self, unsigned key, unsigned, unsigned, unsigned) {
    if (key == 0x406415e3u) {
        self->ConfirmSelection();
    } else if (key == 0x911ab364u) {
        self->RequestOverview();
    }
}

void uiRepSheetRival::ConfirmSelection() {
    if (field_2d != 0) {
        PostOutro();
        return;
    }
    void* const shell = NFS_OBJ(bss_0091CF90, .field_00);
    if (((At<unsigned>(shell, 0x12c) >> 17) & 1u) != 0) {
        AdvanceCareer();
        return;
    }
    void* const owner = field_30;
    if (owner == nullptr) {
        return;
    }
    if (field_2c != 0) {
        SubmitRacingSelection();
        return;
    }
    CommitRace(owner);
}

void uiRepSheetRival::PostOutro() {
    // 0x0055187D.
    void* const carrier = ::nfs::Named<AllocFn>(&::nfs::memory::BumpAllocate)(0x8u);
    if (carrier != nullptr) {
        ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::RaceSheetOff>(carrier);
    }

    // 0x005518B8: the key goes into the scratch slot and is read back
    // out of it at 0x005518BD.
    unsigned interned;
    ::nfs::Named<GetKindFn>(&::nfs::message::MFlowReadyForOutro__GetKind)(&interned);

    unsigned message[4];
    message[0] = interned;
    message[1] = 0u;
    message[2] = 0x10u;
    message[3] = 0u;
    ::nfs::CodeAt<PostFn>(0x00654af0u)(message, 0x20d60dbfu);
}

void uiRepSheetRival::AdvanceCareer() {
    void* const carrier = ::nfs::Named<AllocFn>(&::nfs::memory::BumpAllocate)(0xcu);
    if (carrier != nullptr) {
        void* const state = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
        const unsigned level =
            static_cast<unsigned>(At<unsigned char>(state, 0xb0)) - 1u;
        ::nfs::CodeAt<SetLevelFn>(0x0062c2d0u)(carrier, level);
    }

    auto* const flow = RivalCareerFlow::Current();
    static_cast<volatile RivalCareerFlow*>(flow)->currentStep = 0;
    RivalCareerFlow::Advance(flow);
}

void uiRepSheetRival::SubmitRacingSelection() {
    void* const carrier = ::nfs::Named<AllocFn>(&::nfs::memory::BumpAllocate)(0x8u);
    if (carrier != nullptr) {
        ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::RaceSheetOff>(carrier);
    }

    // 0x005519A4: the field is read again, not carried over.
    void* const sink = ::nfs::attrib::GameplayManager::Current();
    const unsigned value =
        reinterpret_cast<const ::nfs::race::RaceParameters*>(field_30)->EventHash();
    ::nfs::attrib::GameplayManager::StartRaceFromInGame(
        static_cast<::nfs::attrib::GameplayManager*>(sink), value);
}

void uiRepSheetRival::CommitRace(void* owner) {
    // 0x005519D5.
    void* const entry =
        ::nfs::race::RaceDatabase::CreateCustomRace(reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())), reinterpret_cast<::nfs::race::RaceParameters*>(owner));
    reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->SelectCurrentRace(reinterpret_cast<::nfs::race::RaceParameters*>(entry), 2);
    ::nfs::race::RaceDatabase::RetireCustomRace(reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())), entry);
    ::nfs::Named<ResetFn>(&::nfs::frontend::Teardown_57eca0)();
}

void uiRepSheetRival::RequestOverview() {
    // 0x005517C6.
    if (field_2d != 0) {
        return;
    }

    if (field_2e != 0) {
        // 0x005517D8: here a failed allocation returns without stamping.
        void* const carrier = ::nfs::Named<AllocFn>(&::nfs::memory::BumpAllocate)(0x8u);
        if (carrier == nullptr) {
            return;
        }
        ::nfs::frontend::UnpauseEvent::ConstructEntry(carrier);
        return;
    }

    // 0x00551810.
    if (((At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) >> 17) & 1u) != 0) {
        return;
    }

    void* const shell = NFS_OBJ(publishedFrontendController);
    if (field_2c != 0) {
        ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenScreenFn>(
            shell, Literal(NFS_LOCATION_ADDRESS(kInGameOverviewName)), 1, 0, 0);
        return;
    }

    ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenScreenFn>(
        shell, Literal(NFS_LOCATION_ADDRESS(kSafeHouseOverviewName)), 0, 0, 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00561260, nfs::frontend::uiRepSheetRival::Construct);
NFS_DIAGNOSTIC_CODE(0x00561260, nfs::frontend::uiRepSheetRival::Construct);
NFS_BIND_CODE(0x00551790, nfs::frontend::uiRepSheetRival::Notify);
NFS_DIAGNOSTIC_CODE(0x00551790, nfs::frontend::uiRepSheetRival::Notify);

NFS_BIND_CODE(0x00571380, nfs::frontend::uiRepSheetRival::Create);
NFS_DIAGNOSTIC_CODE(0x00571380, nfs::frontend::uiRepSheetRival::Create);
