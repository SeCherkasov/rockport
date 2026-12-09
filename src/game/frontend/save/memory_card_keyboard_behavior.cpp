#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/save/memory_card_keyboard_detail.h"

namespace nfs::frontend {
using namespace memory_card_keyboard_detail;

void MemoryCardKeyboardScreen::RestartScript(void* object, unsigned key) {
    if (object == nullptr) {
        return;
    }
    void* const script = static_cast<::nfs::frontend::FEObject*>(object)->FindScript(Pointer(key));
    if (script == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(object)->MakeScriptCurrent(script, 0);
    At<unsigned>(script, 0x10) = 0;
}

void MemoryCardKeyboardScreen::ClearSummaryEntry(unsigned collection) {
    const char* const package = static_cast<volatile MemoryCardKeyboardScreen*>(this)
                                  ->base.packageName;
    RestartScript(ResolveObject(package, collection), kSummaryScript);
}

void MemoryCardKeyboardScreen::Setup() {
    auto* const live = static_cast<volatile MemoryCardKeyboardScreen*>(this);
    ClearSummaryEntry(kLeftSummary);
    ClearSummaryEntry(kRightSummary);
    ClearSubtree(ResolveObject(live->base.packageName, kLeftSummary));
    ClearSubtree(ResolveObject(live->base.packageName, kRightSummary));
    SelectAttachedByKey_515e90(live->base.packageName, Pointer(kRightSummary));
}

void MemoryCardKeyboardScreen::ShowKeyboard() {
    auto* const live = static_cast<volatile MemoryCardKeyboardScreen*>(this);
    MarkSubtree(live->keyboardPanel);
    RestartScript(ResolveObject(live->base.packageName, kKeyboardObject),
                  kKeyboardOpenScript);
    const unsigned text = FindOrFallback(0x0d48d95f);
    const unsigned title = FindOrFallback(0x70513bd4);
    base.BeginTextInput(0x8f095fd5, 6, reinterpret_cast<const char*>(title), text, 7);
    void* const profile = At<void*>(Pointer(NFS_AT(bss_0091CF90)));
    At<unsigned>(profile, 0x328) = 5;
}

void MemoryCardKeyboardScreen::ClearKeyboardScript() {
    auto* const live = static_cast<volatile MemoryCardKeyboardScreen*>(this);
    ClearSubtree(live->keyboardPanel);
    RestartScript(ResolveObject(live->base.packageName, kKeyboardObject),
                  kKeyboardClearScript);
}

void MemoryCardKeyboardScreen::Notify(volatile unsigned* arguments) {
    const unsigned message = arguments[0];
    if (message == kRequestKeyboard) {
        auto* const live = static_cast<volatile MemoryCardKeyboardScreen*>(this);
        const char* const package = live->base.packageName;
        void* const engine = Engine();
        // Native 527639..527654 reuses the caller's actual four-word packet.
        arguments[3] = 0xff;
        arguments[2] = 0xffffffff;
        arguments[1] = reinterpret_cast<unsigned>(package);
        arguments[0] = kKeyboardClosed;
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(engine), Pointer(arguments[0]),
            reinterpret_cast<const char*>(arguments[1]), __builtin_bit_cast(int, arguments[2]),
            __builtin_bit_cast(int, arguments[3]));
        return;
    }
    if (message == kClearKeyboard || message == kKeyboardClosed) {
        ClearKeyboardScript();
    }
}

}  // namespace nfs::frontend
