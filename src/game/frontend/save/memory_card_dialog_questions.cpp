#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/frontend/save/memcard_prompt_text.h"
#include "game/string/string.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);

namespace {
const char* LocalText(unsigned key) {
    return reinterpret_cast<const char*>(FindOrFallback(key));
}

unsigned CardMode() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags));
}
}  // namespace

int MemoryCardDialogScreen::FormatProfileQuestion(const char* format) {
    char message[0x200];
    str::Format(message, format, profileName, profileName);
    return MemcardPromptText::SetText(this, message);
}

// Native 0x543EB0 holds the selected format across confirmation callbacks.
int MemoryCardDialogScreen::AskCardErrorReply() {
    const unsigned mode = CardMode();
    unsigned key;
    if ((mode & 0x8000u) != 0) {
        key = 0x391a0aacu;
    } else if ((mode & 0x40000u) != 0) {
        key = 0xb0af33a5u;
    } else {
        key = (mode & 0x200000u) != 0 ? 0xd80818f8u : 0x39b3ccbau;
    }
    const char* const format = LocalText(key);
    ShowConfirmation(0x39b3ccbau, 0x04000000u);
    return FormatProfileQuestion(format);
}

// Native 0x543F30 uses the same held-format protocol with a fixed wording.
int MemoryCardDialogScreen::AskCardBusyReply() {
    const char* const format = LocalText(0xba7a8c09u);
    ShowConfirmation(0xba7a8c09u, 0x02000000u);
    return FormatProfileQuestion(format);
}

// Native 0x544210 reads the wording mode only after confirmation returns.
int MemoryCardDialogScreen::AskDeleteReply() {
    ShowConfirmation(0x83f4bb3eu, 0x04000000u);
    const unsigned key = (CardMode() & 0x200000u) != 0
                             ? 0xd80818f8u
                             : 0x83f4bb3eu;
    const char* const format = LocalText(key);
    return FormatProfileQuestion(format);
}

void MemoryCardDialogScreen::AskCardError() {
    AskCardErrorReply();
}

void MemoryCardDialogScreen::AskCardBusy() {
    AskCardBusyReply();
}

void MemoryCardDialogScreen::AskDelete() {
    AskDeleteReply();
}
}  // namespace nfs::frontend
