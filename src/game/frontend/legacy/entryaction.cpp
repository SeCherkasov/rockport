#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/flow/availability_override.h"
#include "game/frontend/flow/content_mode.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/eastereggs.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void FEPlayerCarDB_AwardBonusCars();
}  // namespace nfs::frontend
namespace nfs::sweep23 {
void NFS_THISCALL EasterEggs_ClearGroup(void* self, unsigned key);
}  // namespace nfs::sweep23



// 0x0065C2E0 -- commit the entry a menu row stands for and act on its action
// code.
//
// thiscall with one stack argument (`ret 0x4`): the row number.  The table of
// entries hangs off +0x10 of `this` and its stride is 0x34, written into the
// code as `imul edi,edi,0x34` at 0x0065C2E6.
//
// The head is a refusal: the byte at +0x32 of the entry decides whether the
// row is live at all, and on zero the original falls straight to the epilogue
// at 0x0065C409 without touching anything.  Losing it would let a dead row
// post its action.
//
// The table pointer is reloaded from +0x10 three times over (0x0065C308,
// 0x0065C316, 0x0065C341), because 0x006530B0 between them is opaque; the
// reloads are kept.
//
// The byte at +0x30 is read BEFORE it is set (0x0065C30B..0x0065C313), and the
// value it had decides whether the action runs at all: a row that was already
// marked does its bookkeeping and stops.  Written the other way round the
// action would fire on every press.
//
// 0x0056F0C0 is called with `ecx` pointing at +0x414 of the player record, and
// that is dead: the function's own first two instructions are `push 0x4` and
// `mov ecx,0x8F8408`, so the register never reaches it.  The arithmetic the
// original does for it (0x0065C3C1..0x0065C3C9) is therefore not written here.
// 0x0057F530 in the neighbouring branch is the opposite case -- it opens on
// `mov esi,ecx` -- and its object is computed and passed.
//
// The three posts go through 0x00516C50 with the same two trailing numbers,
// and the second of them is 0x000000FF, not -1: the original pushes it as a
// five-byte `push imm32` at 0x0065C38F, 0x0065C3B0 and 0x0065C3E9.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x006530B0 -- thiscall, one stack argument, `ret 0x4`.
using ApplyFn = void NFS_THISCALL(void* self, unsigned what);

// 0x004AE8F0 -- thiscall, one stack argument, `ret 0x4`.
using PlayFn = void NFS_THISCALL(void* bank, unsigned sound);


// 0x0056F0C0 -- cdecl, no arguments, bare `ret`.  It writes ecx itself.
using ResetCountersFn = void();

}  // namespace

void NFS_THISCALL EasterEggs_ActivateEasterEgg(void* self, unsigned row) {
    auto* const easterEggs = static_cast<volatile EasterEggs*>(self);
    const volatile auto& selected = easterEggs->codes[row];
    if (selected.enabled == 0) {
        return;
    }

    ::nfs::Named<ApplyFn>(&::nfs::sweep23::EasterEggs_ClearGroup)(self, selected.group);

    volatile auto& marked = easterEggs->codes[row];
    const unsigned char wasMarked = marked.active;
    marked.active = 1;

    const volatile auto* const values = easterEggs->codes;
    easterEggs->field_9 = 1;
    easterEggs->field_c = values[row].value;
    easterEggs->field_38 = 0;

    ::nfs::CodeAt<PlayFn>(0x004ae8f0u)(NFS_OBJ(bss_00911FA8, .field_00), 4u);

    if (wasMarked != 0) {
        return;
    }

    const volatile auto& current = easterEggs->codes[row];
    const unsigned action = current.action;

    if (action == 0) {
        ::nfs::frontend::ContentAvailabilityOverride::Byte() = 1;
        return;
    }
    if (action == 1) {
        NFS_OBJ(bss_00926126) = 1;
        NFS_OBJ(bss_00926125) = 1;
        return;
    }
    if (action == 2) {
        ContentMode::RestoreDefault();
        return;
    }
    if (action == 3) {
        PostScreenEvent(NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x98257537u), nullptr, 0xff);
        return;
    }
    if (action == 4) {
        PostScreenEvent(NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x6521e5c2u), nullptr, 0xff);
        ::nfs::Named<ResetCountersFn>(&::nfs::frontend::FEPlayerCarDB_AwardBonusCars)();
        return;
    }
    if (action == 5) {
        PostScreenEvent(NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0xa6813b08u), nullptr, 0xff);
        CareerSettings::EnsureDemoMarker(reinterpret_cast<CareerSettings*>(
            At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10) + 0xa8));
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0065c2e0, nfs::frontend::EasterEggs_ActivateEasterEgg);
NFS_DIAGNOSTIC_CODE(0x0065c2e0, nfs::frontend::EasterEggs_ActivateEasterEgg);
