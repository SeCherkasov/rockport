#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/save/memory_card_dialog_detail.h"
namespace nfs::frontend {
using namespace memory_card_dialog_detail;
void MemoryCardDialogScreen::Setup() {
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0x42adb44c, 0x774e4f02);
    At<void*>(Pending(), 0xcc) = this;
    SetPromptTag(0x6948e2b3u);
}

void MemoryCardDialogScreen::ShowOK(unsigned message, unsigned flags) {
    ShowOKBorrowed(message, flags);
}

void MemoryCardDialogScreen::ShowOKBorrowed(unsigned message, const volatile unsigned& flags) {
    SetTitle_5277f0(this, message);
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) |= flags & 0x0f000000u;
    ApplyChoiceGroup(0, 0, nullptr);
    ApplyChoiceGroup(1, 1, nullptr);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0xfb8b67d1, 0x417b2601);
    SelectAttachedByKey_515e90(Package(this), reinterpret_cast<void*>(0xb8a7c6cd));
    ApplyChoiceGroup(2, 0, nullptr);
    const unsigned char published = View(this)->dialogPublished;
    View(this)->dialogVisible = 1;
    if (published != 1) {
        PublishDialog();
    }
}

void MemoryCardDialogScreen::PublishDialog() {
    const char* const package = Package(this);
    View(this)->dialogPublished = 1;
    Emit(Engine(), 0xc0f2ae7c, package, -4, 0xff);
    const char* const again = Package(this);
    void* const engine = Engine();
    const unsigned hash = str::HashUpperUnsigned(reinterpret_cast<const char*>(NFS_AT(rdata_0089B854)));
    Emit(engine, hash, again, -4, 0xff);
    const unsigned char published = View(this)->dialogPublished;
    At<unsigned char>(Pending(), 0x26) = published;
}

void MemoryCardDialogScreen::ShowKeyboard() {
    ApplyChoiceGroup(1, 1, nullptr);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0xfb8b67d1, 0x4f876b6f);
    SelectAttachedByKey_515e90(Package(this), reinterpret_cast<void*>(0xb8a7c6cd));
    ApplyChoiceGroup(0, 0, nullptr);
    ApplyChoiceGroup(2, 0, nullptr);
    keyboard.ShowKeyboard();
}

void MemoryCardDialogScreen::TranslateButton(void* message) {
    if ((At<unsigned char>(message, 0x1c) & 1u) != 0) {
        return;
    }
    const unsigned button = At<unsigned>(message, 0x10);
    if (button == 0xb8a7c6cc) {
        Flush_518410(Pending(), 1);
    } else if (button == 0xb8a7c6cd) {
        Flush_518410(Pending(), View(this)->buttonMode == 1 ? 1 : 2);
    } else if (button == 0xb8a7c6ce) {
        Flush_518410(Pending(), 3);
    }
    View(this)->dialogVisible = 0;
}
}  // namespace nfs::frontend
