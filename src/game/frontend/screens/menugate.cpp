#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/input/replay/session.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/save/memory_card.h"
#include "game/save/storage_interface.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
}  // namespace nfs::race

// 0x00563D10 -- one turn of the controller that decides whether the in-game
// menu may be on screen.
//
// thiscall with one stack argument (`ret 0x4`); the argument is used exactly
// once, as the token for the local storage tick when 0x0064C9B0 returns null.
//
// The two bytes at +0x2E and +0x2F are the whole state of the gate, and the
// pair at 0x0091CAE0 is its mirror in the shell.  Which way they go depends on
// four questions asked in order (0x00563DC0..0x00563DF1): is the main menu up,
// is the in-game main menu up, is the screen itself busy, and -- on the other
// branch -- is it the photo screen or the pursuit debrief.  The names are in
// the image and are kept at their addresses.
//
// Two things are worth reading twice.
//
// The byte at +0x2E is both the test and the thing cleared: `cmp BYTE PTR
// [edi+0x2e],bl; je <out>` at 0x00563DF3 leaves when the gate was already
// shut, and 0x00563DFC shuts it otherwise.  Turning that into an unconditional
// store would make the two branches below it reachable from a state the
// original never reaches them from.
//
// The drain at 0x00563D60 is a `do`, not a `while`: 0x00660100 is called at
// least once, and its answer is handed to 0x00560DC0 whether it is null or
// not.  The loop ends when the answer is null, so the last hand-off is always
// of a null.
//
// 0x0091CAE0 holds a POINTER -- the original reads `mov eax,ds:0x91cae0` and
// then `BYTE PTR [eax+0x1]` -- and it is re-read before each of the last two
// stores, at 0x00563E6A and 0x00563E73, because the original re-reads it.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00563CB0 -- thiscall, nothing on the stack, bare `ret`.

// 0x005EDFC0 -- thiscall, nothing on the stack, bare `ret`; answer in al.

// 0x00562AB0 -- thiscall, one stack argument, `ret 0x4`.
using DismissFn = void NFS_THISCALL(void* self, unsigned how);

// 0x00660100 -- cdecl, two stack arguments, bare `ret`.
using AcquireFn = void*(unsigned first, unsigned second);

// 0x00660200 -- cdecl, three stack arguments, bare `ret`.
using ReleaseFn = void(unsigned held, unsigned first, unsigned second);

// 0x00560DC0 -- cdecl, one stack argument, bare `ret`.
using HandOffFn = void(void* what);

// 0x00526A20 -- thiscall, nothing on the stack, bare `ret`; answer in al.
using IsBusyFn = bool NFS_THISCALL (void* self);

const char* const kMainMenu = reinterpret_cast<const char*>(NFS_AT(rdata_0089AFBC));
const char* const kInGameMenu = reinterpret_cast<const char*>(NFS_AT(rdata_00897380));
const char* const kPhotoScreen = reinterpret_cast<const char*>(NFS_AT(rdata_00897420));
const char* const kPursuitDebrief = reinterpret_cast<const char*>(NFS_AT(rdata_00897210));

}  // namespace

void NFS_THISCALL UpdateMenuGate_563d10(void* self, unsigned token) {
    auto* const memoryCard = static_cast<::nfs::frontend::MemoryCard*>(self);
    if (At<unsigned>(self, 0x40) == 0 && At<unsigned>(self, 0x38) != 0) {
        static_cast<MemoryCard*>(self)->ProcessQueuedOperation();
    }

    if (memoryCard->field_1f != 0 &&
        memoryCard->field_2a != 0 &&
        static_cast<void*>(::nfs::attrib::GameplayManager::Current()) != nullptr &&
        ::nfs::attrib::GameplayManager::Current()->GetHasPendingSMS() == 0) {
        memoryCard->field_2a = 0;
        memoryCard->field_1f = 0;
        memoryCard->StartAutoSave(0);
    }

    if (::nfs::replay::PlaybackStateWord() != 0u) {
        void* made;
        do {
            made = ::nfs::CodeAt<AcquireFn>(0x00660100u)(8u, 9u);
            ::nfs::CodeAt<HandOffFn>(0x00560dc0u)(made);
        } while (made != nullptr);
    } else {
        static_cast<save::StorageInterface*>(memoryCard->field_c8)->Step(token);
        if (::nfs::replay::CaptureStateWord() != 0u) {
            ::nfs::CodeAt<ReleaseFn>(0x00660200u)(0u, 8u, 9u);
        }
    }

    void* const state = Global<void*>(NFS_AT(bss_0091CF90));
    if (state == nullptr) {
        return;
    }
    if (((At<unsigned>(state, 0x12c) >> 4) & 1u) != 0) {
        return;
    }

    const bool menuUp =
        NameExists_516b50(Global<void*>(NFS_AT(publishedFrontendController)), kMainMenu) ||
        NameExists_516b50(Global<void*>(NFS_AT(publishedFrontendController)), kInGameMenu) ||
        static_cast<::nfs::frontend::MemoryCard*>(self)->IsAutoSaveIconVisible() != 0;

    if (!menuUp) {
        if (memoryCard->field_2e == 0) {
            return;
        }
        memoryCard->field_2e = 0;

        FEManager* const gate = FEManager::Current();
        if (gate->allowControllerPromptsDuringSimulation != 0) {
            return;
        }
        if (memoryCard->field_2f != 0) {
            memoryCard->field_2f = 0;
            return;
        }
        gate->allowControllerPromptsDuringSimulation = 1;
        FEManager::Current()->controllerPromptsBlocked = 0;
        return;
    }

    FEManager* const gate = FEManager::Current();
    if (gate->allowControllerPromptsDuringSimulation == 0 && Global<unsigned>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6u) {
        return;
    }

    if (NameExists_516b50(Global<void*>(NFS_AT(publishedFrontendController)), kPhotoScreen) ||
        NameExists_516b50(Global<void*>(NFS_AT(publishedFrontendController)), kPursuitDebrief)) {
        memoryCard->field_2f = 1;
    }

    memoryCard->field_2e = 1;
    ::nfs::frontend::FEManager::Current()->allowControllerPromptsDuringSimulation = 0;
    FEManager::Current()->controllerPromptsBlocked = 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00563d10, nfs::frontend::UpdateMenuGate_563d10);
NFS_DIAGNOSTIC_CODE(0x00563d10, nfs::frontend::UpdateMenuGate_563d10);
