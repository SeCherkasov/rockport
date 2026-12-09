#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/input/frontend_cursor.h"
#include "game/frontend/screens/icon_scroller_menu.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned NFS_THISCALL ForwardMember_50e780(void*);
void SetLastButton_571eb0(const char*, unsigned char);
}  // namespace nfs::frontend
namespace nfs::sweep52 {
void SetPrompt_525d50(const char*, const char*);
}

namespace nfs::frontend {
namespace {
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using RefreshFn = void NFS_THISCALL(void*);
using Ask = bool NFS_THISCALL(void*, void*);
using Move = void NFS_THISCALL(void*);
using Step = void NFS_THISCALL(void*, int);
using Settle = bool NFS_THISCALL(void*);
using Relay = void NFS_THISCALL(void*, unsigned, void*, unsigned, unsigned);
}  // namespace

void IconScrollerMenu::HandleMessage(unsigned message, void* first,
                                    unsigned second, unsigned third) {
    HandleMessageArguments(message, first, second, third);
}

void IconScrollerMenu::HandleMessageArguments(
    const unsigned& message, void*& first, unsigned& second, unsigned& third) {
    auto* const fields = static_cast<volatile IconScrollerMenu*>(this);
    void* const control = &scroller;
    const unsigned key = static_cast<const volatile unsigned&>(message);
    switch (key) {
        case 0x72619778u: {
            if (fields->scroller.horizontal != 0 || fields->scroller.inputLive == 0) {
                return;
            }
            void* const selected = fields->scroller.selected;
            auto* const ask = Slot<Ask>(control, 0x18);
            if (!ask(control, selected)) {
                static_cast<IconPanel*>(control)->Scroll(-1);
            }
            Slot<RefreshFn>(this, 0xc)(this);
            return;
        }
        case 0x35f8620bu:
            fields->selectionRequested = 1;
            return;
        case 0x0c407210u: {
            if (fields->scroller.inputLive == 0) {
                return;
            }
            void* const selected = fields->scroller.selected;
            if (At<unsigned char>(selected, 0x20) != 0) {
                return;
            }
            void* const image = At<void*>(selected, 0x10);
            void* const pressed = static_cast<void* const volatile&>(first);
            if (pressed != image) {
                return;
            }
            const char* const package = fields->base.packageName;
            const unsigned state = ForwardMember_50e780(control);
            SetLastButton_571eb0(package, static_cast<unsigned char>(state));
            void* const current = fields->scroller.selected;
            const bool relayPress =
                current != nullptr && At<unsigned char>(current, 0x45) != 0;
            const unsigned heldThird = static_cast<const volatile unsigned&>(third);
            const unsigned heldSecond = static_cast<const volatile unsigned&>(second);
            if (relayPress) {
                Slot<Relay>(control, 0x10)(
                    control, 0x0c407210u, pressed, heldSecond, heldThird);
                return;
            }
            RememberMessage(0x0c407210u, reinterpret_cast<unsigned>(pressed),
                            heldSecond, heldThird);
            const char* const freshPackage = fields->base.packageName;
            fields->scroller.inputLive = 0;
            void* const registry = NFS_OBJ(publishedFrontendController);
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(registry), 0x587c018bu, freshPackage, 0);
            return;
        }
        case 0x84378befu: {
            const unsigned previous = fields->previousSelectionWord;
            fields->selectionPending = 0;
            fields->selectionRestored = 1;
            fields->selectionWord = previous;
            return;
        }
        case 0x911ab364u: {
            void* const heldFirst = static_cast<void* const volatile&>(first);
            const unsigned heldSecond = static_cast<const volatile unsigned&>(second);
            const unsigned heldThird = static_cast<const volatile unsigned&>(third);
            fields->pendingFirst = reinterpret_cast<unsigned>(heldFirst);
            const char* const package = fields->base.packageName;
            fields->pendingMessage = 0x911ab364u;
            fields->pendingSecond = heldSecond;
            fields->pendingThird = heldThird;
            fields->scroller.inputLive = 0;
            SetLastButton_571eb0(package, 0);
            return;
        }
        case 0x911c0a4bu:
        case 0xb5971bf1u: {
            const unsigned char horizontal = fields->scroller.horizontal;
            if ((key == 0x911c0a4bu && horizontal != 0) ||
                (key == 0xb5971bf1u && horizontal == 0)) {
                return;
            }
            if (fields->scroller.inputLive == 0) {
                return;
            }
            static_cast<IconPanel*>(control)->Scroll(1);
            Slot<RefreshFn>(this, 0xc)(this);
            return;
        }
        case 0x9120409eu: {
            if (fields->scroller.horizontal == 0 || fields->scroller.inputLive == 0) {
                return;
            }
            if (fields->scroller.wrap != 0) {
                Slot<Step>(control, 0x38)(control, -1);
            } else {
                Slot<Step>(control, 0x34)(control, -1);
            }
            Slot<RefreshFn>(this, 0xc)(this);
            return;
        }
        case 0xc3960eb9u: {
            const char* const package = fields->base.packageName;
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(package, 0x99344537u, 0x001744b3u, 1);
            return;
        }
        case 0x9803f6e2u: {
            // Native uses these two actual argument cells as cursor outputs.
            ::nfs::frontend::FrontendCursor::ReadPosition(
                reinterpret_cast<float*>(&third), reinterpret_cast<float*>(&second));
            void* const hitRegion = fields->scroller.hitRegion;
            const unsigned yWord = *reinterpret_cast<volatile Word*>(&second);
            const unsigned xWord = *reinterpret_cast<volatile Word*>(&third);
            using Inside = bool(unsigned, unsigned, void*);
            if (CodeAt<Inside>(0x0054e760u)(xWord, yWord, hitRegion)) {
                if (input::CursorState::Global().buttons[0].held != 0) {
                    void* const selected = fields->scroller.selected;
                    const unsigned image = At<Word>(selected, 0x10);
                    const char* const package = fields->base.packageName;
                    void* const registry = NFS_OBJ(publishedFrontendController);
                    ScreenEventQueue::QueueWithDefaultCommand(
                        reinterpret_cast<const ScreenPackageStack*>(registry), 0x0c407210u, package,
                        static_cast<int>(image));
                    fields->cursorAnnounced = 1;
                } else if (fields->cursorAnnounced != 0) {
                    void* const selected = fields->scroller.selected;
                    const unsigned image = At<Word>(selected, 0x10);
                    const char* const package = fields->base.packageName;
                    void* const registry = NFS_OBJ(publishedFrontendController);
                    ScreenEventQueue::QueueWithDefaultCommand(
                        reinterpret_cast<const ScreenPackageStack*>(registry), 0x936a6a7fu, package,
                        static_cast<int>(image));
                }
            }
            if (!Slot<Settle>(control, 0x2c)(control)) {
                return;
            }
            Slot<RefreshFn>(this, 0xc)(this);
            return;
        }
        case 0xc519bfc3u: {
            void* const selected = fields->scroller.selected;
            if (At<unsigned char>(selected, 0x46) == 0) {
                return;
            }
            const char* const package = fields->base.packageName;
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(package, 0x99344537u, 0x0016a259u, 1);
            using Sound = void NFS_THISCALL(void*, int);
            void* const dispatcher = NFS_OBJ(bss_00911FA8, .field_00);
            CodeAt<Sound>(0x004ae8f0u)(dispatcher, 4);
            const char* const promptPackage = fields->base.packageName;
            const char* const prompt = At<const char*>(selected, 0x48);
            sweep52::SetPrompt_525d50(prompt, promptPackage);
            void* const world = NFS_OBJ(bss_0091CF90, .field_00);
            void* const data = At<void*>(world, 0x10);
            const unsigned kind = At<Word>(selected, 0x2c);
            void* const flags = reinterpret_cast<void*>(reinterpret_cast<unsigned>(data) + 0xa8u);
            if (kind == 0x6f547e4cu) {
                At<Word>(flags, 4) |= 0x40u;
            } else if (kind == 0xa15e4505u) {
                At<Word>(flags, 4) |= 0x100u;
            } else if (kind == 0xee1edc76u) {
                At<Word>(flags, 4) |= 0x80u;
            }
            return;
        }
        case 0xc98356bau:
            Slot<Move>(control, 4)(control);
            return;
        case 0xe1fde1d1u: {
            const unsigned heldThird = fields->pendingThird;
            void* const table = At<void*>(control, 0);
            const unsigned heldSecond = fields->pendingSecond;
            const unsigned heldFirst = fields->pendingFirst;
            const unsigned heldMessage = fields->pendingMessage;
            At<Relay*>(table, 0x10)(control, heldMessage,
                reinterpret_cast<void*>(heldFirst), heldSecond, heldThird);
            return;
        }
        default:
            return;
    }
}
}  // namespace nfs::frontend
