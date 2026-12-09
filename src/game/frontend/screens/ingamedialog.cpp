#include "game/runtime/flow/manager.h"
#include "game/sim/cinematic_storage.h"
#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/screen_presence.h"
#include "core/hook.h"
#include "game/frontend/packages/package_manager.h"
#if defined(__linux__)
#include "core/log.h"
#endif
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool ScreenIsUp_569bb0();
unsigned DefaultMessage_512520();
unsigned NFS_THISCALL Field1c_591e70(void* self, const char* name);
void NFS_THISCALL Release_78d1d0(void* self);
}  // namespace nfs::frontend
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::message {
void* NFS_THISCALL Construct_623a90(void* self, void* payload, unsigned second, unsigned third);
}  // namespace nfs::message
namespace nfs::net {
void* OnceObject_794790();
}  // namespace nfs::net
namespace nfs::stl {
}  // namespace nfs::stl



// 0x00549460, 567 bytes, cdecl, bare `ret` -- one stack word and the answer in
// al. The word is a message identifier: 0x0054AEF0 reaches here with
// `mov eax,0xccc6b264` folded into a `setne`/`dec`/`and` pair, so it is either
// that hash or zero, and 0x0054FF10, 0x005A4820 and 0x00761B30 do the same.
// ecx is not read; the `push ecx` of the prologue is the SEH object slot, not
// `this`.
//
// The body asks whether the in-game dialog may be raised now, raises it if it
// may, and answers whether the caller is done with the question. Three answers
// exist and they are not the same thing:
//
//   * true from the three head guards -- somebody already answered it. The
//     dialog is up (0x0091CA60 holds its handle), or the byte at 0x0091CA65
//     says it has been raised this frame, or the once-object at 0x00794790 has
//     its first word set;
//   * false -- refused. Some screen that must not be interrupted is up, or the
//     mode is one of the three that never takes a dialog. The byte at
//     0x0091CA58 is left set, and that is the whole record the refusal leaves;
//   * true from the tail -- raised. 0x0091CA58 is cleared, 0x0091CA65 set, and
//     the handle 0x005989B0 answers with is kept in 0x0091CA60.
//
// The screens that refuse are named by their .fng files and asked for by name
// through 0x00516B50, which is the registry's "is a screen with this name up"
// -- `this` is the registry at 0x0091CADC and the name is the one stack word.
// Six names are asked in two groups. The first five refuse outright:
// ControllerUnplugged.fng, the fade screen (0x00569BB0 asks for that one),
// Loading.fng and WS_Loading.fng, plus the modes 4, 5 and 1 read out of
// 0x00925E90. The last two -- Pause_Main.fng and PostRace_Results.fng -- are
// asked only in mode 6, and refusing them is not the same refusal: it falls
// into the tail's own guard on 0x0091D268 rather than into the plain refusal.
// That is the `jne 0x5495B2` at 0x0054953E and 0x0054954E, and the mode-6 test
// at 0x0054952A jumps to the same place, so a mode that is not 6 skips those
// two names entirely and goes straight on.
//
// The pause block (0x00549550..0x00549599) runs only in mode 6 with neither of
// those two screens up. It sets 0x0091CA58 and, the first time only
// (0x0091CA64), asks 0x00542670 whether the game may be paused; on a yes it
// takes 0x14 bytes off the bump allocator and constructs a request object in
// them. The allocation is what the SEH frame of the prologue exists for -- the
// block goes into the frame slot at 0x0054957C and the try level into the one
// at 0x00549582 -- and neither is game state: we build without exceptions and
// the frame is not reproduced. The block being null is the original's own path
// and the flag is set either way.
//
// The tail needs 0x0091D268 and gives up without it. It drops the record the
// name in 0x008F3260 stands for (0x00591E70 answers a field of it and
// 0x0078D1D0 frees the pointer at +0x04 of that field plus 0x2C), settles the
// identifier -- the argument when it is not zero, otherwise whatever 0x00512520
// works out, and only when 0x0091CA5C is still empty -- and hands seven words
// to 0x005989B0. Mode 6 takes InGameDialog.fng with kind 1 and the pair
// 0x12B277AA; anything else takes the empty string with kind 4 and the pair
// 0xA94D69F2.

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

// 0x00794790: the once-object of the telemetry pair. cdecl, nothing on the
// stack. Replaced by nfs::net::OnceObject_794790, hence CodeAt.
using OnceFn = void*();

// 0x0078B350: `mov eax,[ecx]; test; setne al; ret` -- is the first word set.
// thiscall, nothing on the stack. Replaced by nfs::stl::FirstWordSet, hence
// CodeAt.
using FirstWordSetFn = bool NFS_THISCALL(const void* self);

// 0x00569BB0: is the fade screen up. cdecl, nothing on the stack. Replaced by
// nfs::frontend::ScreenIsUp_569bb0, hence CodeAt.
using FadeUpFn = bool();

// 0x00542670: may the game be paused. cdecl, three words, the answer in al.
// Not ours.
using MayPauseFn = unsigned char(int first, int second, int third);

// 0x00627400: the bump allocator. cdecl, one word. Replaced by
// nfs::memory::BumpAllocate, hence CodeAt.
using AllocFn = void*(unsigned size);

// 0x00623A90: vtable 0x008A7110 and three words. thiscall, `ret 0xC`. Replaced
// by nfs::message::Construct_623a90, hence CodeAt.
using ConstructFn = void* NFS_THISCALL(void* self, void* payload,
                                       unsigned second, unsigned third);


// 0x00591E70: one field of the record that name stands for, zero when there is
// no record. thiscall, `ret 0x4`. Replaced by nfs::frontend::Field1c_591e70,
// hence CodeAt.
using Field1cFn = unsigned NFS_THISCALL(void* table, const char* name);

// 0x0078D1D0: free the pointer at +0x04 and null it. thiscall, nothing on the
// stack. Not ours.
using ReleaseFn = void NFS_THISCALL(void* self);

// 0x00512520: works out which message the dialog stands for. cdecl, nothing on
// the stack. Ours (frontend/defaultmessage.cpp), hence CodeAt.
using DefaultIdFn = unsigned();

// 0x005989B0: raise the dialog. cdecl, seven words, the handle in eax. Not
// ours.
using RaiseFn = void*(void* owner, const char* name, int kind, unsigned first,
                      unsigned second, unsigned third, unsigned message);

bool ScreenUp(void* registry, unsigned name) {
    return NameExists_516b50(registry, reinterpret_cast<const char*>(name));
}

// 0x00549550..0x00549599 -- the once-only pause request of mode 6.
void AskForPause() {
    const unsigned char asked = NFS_OBJ(bss_0091CA64);
    Global<unsigned char>(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest())) = 1u;
    if (asked != 0) {
        return;
    }
    if (::nfs::CodeAt<MayPauseFn>(0x00542670u)(0, 1, 0) != 1) {
        return;
    }
    void* const request = ::nfs::Named<AllocFn>(&::nfs::memory::BumpAllocate)(0x14u);
    if (request != nullptr) {
        ::nfs::Named<ConstructFn>(&::nfs::message::Construct_623a90)(request, nullptr, 0u, 0u);
    }
    NFS_OBJ(bss_0091CA64) = 1u;
}

// 0x005495D4..0x00549685 -- the raise itself, reached only with 0x0091D268 set.
bool Raise(unsigned message) {
    const unsigned record = ::nfs::Named<Field1cFn>(&::nfs::frontend::Field1c_591e70)(
        FEPackageManager::Current(),
        Global<const char*>(NFS_AT(data_008F3260)));
    if (record != 0u) {
        ::nfs::Named<ReleaseFn>(&::nfs::frontend::Release_78d1d0)(
            reinterpret_cast<void*>(record + 0x2cu));
    }

    if (NFS_OBJ(bss_0091CA5C) == 0u) {
        NFS_OBJ(bss_0091CA5C) =
            message != 0u ? message
                          : ::nfs::Named<DefaultIdFn>(&::nfs::frontend::DefaultMessage_512520)();
    }
    const unsigned settled = NFS_OBJ(bss_0091CA5C);

    const bool inRace = Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6;
    Global<unsigned char>(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest())) = 0u;
    NFS_OBJ(bss_0091CA65, .field_00) = 1u;

    void* const owner = At<void*>(NFS_OBJ(bss_0091D268), 0x10);
    if (inRace) {
        ::nfs::frontend::ActiveInGameDialogSlot() = ::nfs::CodeAt<RaiseFn>(0x005989b0u)(
            owner, reinterpret_cast<const char*>(NFS_AT(rdata_0089736C)),  // InGameDialog
            1, 0x417b2601u, 0x12b277aau, 0x12b277aau, settled);
    } else {
        ::nfs::frontend::ActiveInGameDialogSlot() = ::nfs::CodeAt<RaiseFn>(0x005989b0u)(
            owner, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),  // ""
            4, 0x417b2601u, 0xa94d69f2u, 0xa94d69f2u, settled);
    }
    return true;
}

}  // namespace

#if defined(__linux__)
// Native focus policy: enqueue the same EPause used by the existing dialog
// path (0x00549550), without its unrelated dialog-request latch. Only the
// focus-loss edge in an active race may pause; a movie/loading transition
// never leaves a request for a later frame. Regaining focus never unpauses.
void ServiceFocusPause(bool active) {
    static bool wasActive = true;
    if (active == wasActive) return;
    wasActive = active;
    ::nfs::LogInfo("Linux window focus: active=%u", static_cast<unsigned>(active));
    if (active) return;

    // QuickGame_ShouldPauseInput (0x006EED40) allows player input only in
    // simulation state 3 with no NIS singleton at 0x009885C8. GameFlow 6
    // alone also covers prerace movies and loading.
    void* const simulation = NFS_OBJ(bss_009885E0);
    void* const movie = Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    if (Global<int>(NFS_AT(publishedGameFlow,
            __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6 ||
        !simulation || At<unsigned>(simulation, 0x2c) != 3u ||
        Global<void*>(::nfs::sim::CinematicDirectorAddress()) != nullptr ||
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()) == nullptr ||
        (movie && At<unsigned>(movie, 0x11c) == 5u)) {
        ::nfs::LogInfo("Linux focus pause: ignored outside active race");
        return;
    }
    void* const registry = NFS_OBJ(publishedFrontendController);
    if (!registry) return;
    if (ScreenUp(registry, NFS_AT(rdata_00897464))) { // Pause_Main.fng
        ::nfs::LogInfo("Linux focus pause: existing pause retained");
        return;
    }
    if (ScreenUp(registry, NFS_AT(rdata_0089E778)) || // PostRace_Results.fng
        ScreenUp(registry, NFS_AT(rdata_0089CBF0)) || // ControllerUnplugged.fng
        ScreenUp(registry, NFS_AT(rdata_0089E7A0)) || // Loading.fng
        ScreenUp(registry, NFS_AT(rdata_0089E790)) || // WS_Loading.fng
        ::nfs::Named<FadeUpFn>(&::nfs::frontend::ScreenIsUp_569bb0)()) return;
    if (::nfs::CodeAt<MayPauseFn>(0x00542670u)(0, 1, 0) != 1) return;
    void* const request = ::nfs::Named<AllocFn>(&::nfs::memory::BumpAllocate)(0x14u);
    if (!request) return;
    ::nfs::Named<ConstructFn>(&::nfs::message::Construct_623a90)(request, nullptr, 0u, 0u);
    ::nfs::LogInfo("Linux focus pause: EPause requested");
}
#endif

bool RaiseInGameDialog_549460(unsigned message) {
    if (::nfs::CodeAt<FirstWordSetFn>(0x0078b350u)(
            ::nfs::Named<OnceFn>(&::nfs::net::OnceObject_794790)())) {
        return true;
    }
    if (::nfs::frontend::ActiveInGameDialogSlot() != nullptr) {
        return true;
    }
    if (NFS_OBJ(bss_0091CA65, .field_00) == 1u) {
        return true;
    }

    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x180) = 0u;
    void* const registry = NFS_OBJ(publishedFrontendController);

    bool refused = ScreenUp(registry, NFS_AT(rdata_0089CBF0));  // ControllerUnplugged.fng
    if (!refused) {
        const int mode = Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state)));
        refused = mode == 4 || mode == 5 || mode == 1;
    }
    if (!refused) {
        refused = ::nfs::Named<FadeUpFn>(&::nfs::frontend::ScreenIsUp_569bb0)();
    }
    if (!refused) {
        refused = ScreenUp(registry, NFS_AT(rdata_0089E7A0));  // Loading.fng
    }
    if (!refused) {
        refused = ScreenUp(registry, NFS_AT(rdata_0089E790));  // WS_Loading.fng
    }
    if (refused) {
        Global<unsigned char>(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest())) = 1u;
        return false;
    }

    // Mode 6 asks two more names, and the pause block below is reached only
    // when neither is up. A mode that is not 6 skips both and goes to the
    // 0x0091D268 guard directly.
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6 &&
        !ScreenUp(registry, NFS_AT(rdata_00897464)) &&    // Pause_Main.fng
        !ScreenUp(registry, NFS_AT(rdata_0089E778))) {    // PostRace_Results.fng
        AskForPause();
        return false;
    }

    if (NFS_OBJ(bss_0091D268) == nullptr) {
        Global<unsigned char>(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest())) = 1u;
        return false;
    }
    return Raise(message);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00549460, nfs::frontend::RaiseInGameDialog_549460);
NFS_DIAGNOSTIC_CODE(0x00549460, nfs::frontend::RaiseInGameDialog_549460);
