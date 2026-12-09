#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/save/memory_card_dialog_detail.h"
#include "game/frontend/save/memcard_prompt_text.h"

namespace nfs::frontend {
void NFS_THISCALL SetWideText_527740(void*, const void*);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);

using namespace memory_card_dialog_detail;

__attribute__((noipa))
void MemoryCardDialogScreen::SetDialogText(void* text) {
    unsigned reply = SetDialogTextOpaque(text);
    asm volatile("" : "+a"(reply) :: "memory");
}

// Native 54FA70 has opaque terminal register values; the public API is void.
__attribute__((noipa))
unsigned MemoryCardDialogScreen::SetDialogTextOpaque(void* text) {
    void* heldText = text;
    asm volatile("" : "+r"(heldText) :: "memory");
    if (heldText == nullptr) {
        MemcardPromptText::SetText(this,
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        return ResetChoiceGroupsOpaque();
    }

    SetWideText_527740(this, heldText);
    void* const panel = View(this)->keyboard.keyboardPanel;
    At<unsigned>(panel, 0x1c) |= 2u;
    const char* const package = Package(this);
    if (package == nullptr) {
        return reinterpret_cast<unsigned>(panel);
    }
    void* const owner = LookupName(Engine(), package);
    if (owner == nullptr) {
        return 0;
    }
    void* const collection = FindByMatcher(owner,
        reinterpret_cast<const void*>(0x47ff4e7cu));
    if (collection == nullptr) {
        return 0;
    }
    void* const entry = static_cast<::nfs::frontend::FEObject*>(collection)->FindScript(
        reinterpret_cast<const void*>(0xe18da018u));
    if (entry == nullptr) {
        return 0;
    }
    const unsigned reply = reinterpret_cast<unsigned>(
        static_cast<::nfs::frontend::FEObject*>(collection)->MakeScriptCurrent(entry, 0));
    At<unsigned>(entry, 0x10) = 0;
    return reply;
}

__attribute__((noipa))
void MemoryCardDialogScreen::ShowConfirmation(unsigned title, unsigned shape) {
    // SetTitle may modify the original shape word before its first read.
    asm volatile("" : "+m"(shape) :: "memory");
    unsigned reply = ShowConfirmationBorrowed(title, shape);
    asm volatile("" : "+a"(reply) :: "memory");
}

unsigned MemoryCardDialogScreen::ShowConfirmationBorrowed(
    unsigned title, const volatile unsigned& shape) {
    SetTitle_5277f0(this, title);
    const unsigned lateShape = shape;
    const unsigned flags = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags));
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) = flags | (lateShape & 0x0f000000u);

    const unsigned reply = ConfigureConfirmationButtons();
    const bool published = View(this)->dialogPublished == 1;
    View(this)->dialogVisible = 1;
    return published ? reply : PublishConfirmation();
}

unsigned MemoryCardDialogScreen::ConfigureConfirmationButtons() {
    ApplyChoiceGroup(0, 1, nullptr);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)),
                          0xf9363f30u, 0x417b25e4u);
    ApplyChoiceGroup(1, 1, nullptr);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)),
                          0xfb8b67d1u, 0x70e01038u);
    SelectAttachedByKey_515e90(Package(this),
        reinterpret_cast<const void*>(0xb8a7c6ccu));
    return ApplyChoiceGroupOpaque(2, 0, nullptr);
}

unsigned MemoryCardDialogScreen::PublishConfirmation() {
    const char* const package = Package(this);
    View(this)->dialogPublished = 1;
    void* const engine = Engine();
    Emit(engine, 0xc0f2ae7cu, package, -4, 0xff);

    const char* const initializedPackage = Package(this);
    void* const initializedEngine = Engine();
    const unsigned initialize = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B854)));
    Emit(initializedEngine, initialize, initializedPackage, -4, 0xff);
    const unsigned char published = View(this)->dialogPublished;
    void* const pending = Pending();
    At<unsigned char>(pending, 0x26) = published;
    return reinterpret_cast<unsigned>(pending);
}
}  // namespace nfs::frontend
