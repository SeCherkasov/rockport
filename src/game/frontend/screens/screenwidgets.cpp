#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/career/rap_sheet_rival_streamer.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/uirepsheetrival.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* QueueGarage_7a2920();;
using QueueGarage_7a2920Fn = void*();;
int NFS_THISCALL Publish_548020(void* self);;
using Publish_548020Fn = int NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned Choose_511820();
}  // namespace nfs::frontend



// 0x00551A20, 596 bytes, thiscall, bare `ret` -- `this` in ecx and nothing on
// the stack. The one caller is 0x00561260. The `push ecx` of the prologue is a
// four-byte local, not an argument: 0x00551BC0 takes its address and 0x00551BC6
// fills it.
//
// The head is one shape written out five times: the screen name at `this`+0x10
// is looked up (0x00516AF0), the widget of that owner carrying a key is found
// (0x005B8550), and the widget is kept only when its +0x18 says 1. A refusal at
// any of the four steps stores a null rather than leaving the field alone. The
// five keys and where they land:
//
//   0xC1F62308 -> +0x34   0x7FE4020F -> +0x38   0x26869897 -> +0x3C
//   0xF5A2A087 -> +0x40   0x2CBE1DD0 -> +0x44
//
// The fifth block is spelled with `jne` where the other four use `je`
// (0x00551B18), which is the same question written the other way round and the
// same answer.
//
// Three of the five are then copied into the sub-object at `this`+0x48 --
// +0x34 to +0x2C of it, +0x40 to +0x30, +0x44 to +0x34 -- along with the
// global at 0x0091CA3C, and all three are walked by 0x00514C70. So are the
// other two, +0x38 and +0x3C, after the sub-object is settled by 0x00530240;
// that settle runs only when the byte at +0x18 of the sub-object is clear.
//
// 0x00511820 answers one hash out of thirteen for the mode the game is in. The
// `mov ecx,esi` in front of the call (0x00551B7E) is dead: 0x00511820 opens
// with a call of its own and never reads ecx. That hash is remembered in +0x24
// of the two widgets at +0x38 and +0x3C -- but only when it differs from what
// is already there, and the flags at +0x1C get 0x02400000 in the same breath.
// It is also the word 0x00508B10 is handed the address of.
//
// The tail sends one message, and which one is three questions deep. Two bytes
// at +0x2C and +0x2D both set send 0x34297CB0. Otherwise bit 17 of +0x12C of
// the screen object at 0x0091CF90 decides: set, and 0x007A2920 runs, the byte
// at +0xB0 of [0x0091CF90]+0x10 becomes the new 0x0091CA3C, and two messages go
// out (0x0B21A45F then 0xB4C144B1); clear, and one goes out (0xAF922178). Every
// message carries the same three trailing words -- the screen name, -4 and 0xFF.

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

unsigned char* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x00516AF0: the owner a screen name stands for. thiscall on the registry,
// `ret 0x4`. Replaced by nfs::frontend::LookupName, hence CodeAt.

// 0x005B8550: the widget of that owner carrying one key. thiscall, `ret 0x4`.
// Replaced by nfs::frontend::FindByMatcher, hence CodeAt.

// 0x00511820: one hash out of thirteen for the mode the game is in. cdecl,
// nothing on the stack. Replaced by nfs::frontend::Choose_511820, hence CodeAt.
using ChooseFn = unsigned();

// 0x00508B10: forwards five words to 0x00508560 on the object at 0x0091A098.
// cdecl, five words, bare `ret`. Not ours.
using ForwardFn = void(unsigned* slot, int flag, void* callback, void* screen,
                       int last);

// 0x007A2920: cdecl, nothing on the stack, bare `ret`. Not ours.
using StepFn = void* ();

// 0x00516BE0: post one message. thiscall on the registry, `ret 0x10`. Not
// ours.

// 0x00548020: thiscall, nothing on the stack, bare `ret`. Not ours.
using TailFn = int NFS_THISCALL (void* self);

// The four steps the original writes out five times.
void* WidgetForKey(void* self, unsigned key) {
    const char* const screen = At<const char*>(self, 0x10);
    if (screen == nullptr) {
        return nullptr;
    }
    void* const owner = ScreenPackageStack::FindCurrentPackage(screen);
    if (owner == nullptr) {
        return nullptr;
    }
    void* const widget = static_cast<FEPackage*>(owner)->FindObjectByHash(key);
    if (widget == nullptr) {
        return nullptr;
    }
    if (At<unsigned>(widget, 0x18) != 1u) {
        return nullptr;
    }
    return widget;
}

// +0x24 remembers the hash and +0x1C gains 0x02400000, but only when the hash
// is not the one already there.
void RememberChoice(void* widget, unsigned chosen) {
    if (widget == nullptr) {
        return;
    }
    if (At<unsigned>(widget, 0x24) == chosen) {
        return;
    }
    const unsigned flags = At<unsigned>(widget, 0x1c) | 0x02400000u;
    At<unsigned>(widget, 0x24) = chosen;
    At<unsigned>(widget, 0x1c) = flags;
}

void Post(const char* screen, unsigned key) {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), key, screen, -4, 0xff);
}

}  // namespace

void NFS_THISCALL SettleScreenWidgets_551a20(void* self) {
    auto* const uirepsheetrival = static_cast<::nfs::frontend::uiRepSheetRival*>(self);
    uirepsheetrival->field_34 = WidgetForKey(self, 0xc1f62308u);
    uirepsheetrival->field_38 = WidgetForKey(self, 0x7fe4020fu);
    uirepsheetrival->field_3c = WidgetForKey(self, 0x26869897u);
    uirepsheetrival->field_40 = WidgetForKey(self, 0xf5a2a087u);
    uirepsheetrival->field_44 = WidgetForKey(self, 0x2cbe1dd0u);

    unsigned char* const panel = Field(self, 0x48);
    At<unsigned>(panel, 0x10) = NFS_OBJ(bss_0091CA3C);
    At<void*>(panel, 0x2c) = uirepsheetrival->field_34;
    At<void*>(panel, 0x30) = uirepsheetrival->field_40;
    At<void*>(panel, 0x34) = uirepsheetrival->field_44;

    FEObject::HideTree(reinterpret_cast<FEObject*>(uirepsheetrival->field_34));
    FEObject::HideTree(static_cast<FEObject*>(At<void*>(panel, 0x30)));
    FEObject::HideTree(static_cast<FEObject*>(At<void*>(panel, 0x34)));

    if (At<unsigned char>(panel, 0x18) == 0) {
        reinterpret_cast<::nfs::frontend::RapSheetRivalStreamer*>(panel)->LoadTextures();
    }

    FEObject::HideTree(reinterpret_cast<FEObject*>(uirepsheetrival->field_38));
    FEObject::HideTree(reinterpret_cast<FEObject*>(uirepsheetrival->field_3c));

    // 0x00511820 takes nothing; the `mov ecx,esi` in front of the call is dead.
    unsigned chosen = ::nfs::Named<ChooseFn>(&::nfs::frontend::Choose_511820)();

    RememberChoice(uirepsheetrival->field_38, chosen);
    RememberChoice(uirepsheetrival->field_3c, chosen);

    ::nfs::CodeAt<ForwardFn>(0x00508b10u)(
        &chosen, 1, CodeAddress<void*>(0x0052edf0u), self, 0);

    if (uirepsheetrival->field_2c != 0 &&
        uirepsheetrival->field_2d != 0) {
        Post(At<const char*>(self, 0x10), 0x34297cb0u);
    } else {
        void* const screenObject = NFS_OBJ(bss_0091CF90, .field_00);
        if (((At<unsigned>(screenObject, 0x12c) >> 0x11) & 1u) != 0) {
            ::nfs::Named<::nfs::frontend::QueueGarage_7a2920Fn>(&::nfs::frontend::QueueGarage_7a2920)();
            NFS_OBJ(bss_0091CA3C) = At<unsigned char>(
                At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0xb0);
            Post(At<const char*>(self, 0x10), 0x0b21a45fu);
            Post(At<const char*>(self, 0x10), 0xb4c144b1u);
        } else {
            Post(At<const char*>(self, 0x10), 0xaf922178u);
        }
    }

    ::nfs::Named<::nfs::frontend::Publish_548020Fn>(&::nfs::frontend::Publish_548020)(self);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00551a20, nfs::frontend::SettleScreenWidgets_551a20);
NFS_DIAGNOSTIC_CODE(0x00551a20, nfs::frontend::SettleScreenWidgets_551a20);
