#include "game/frontend/input/joy_input.h"
#include "game/frontend/text/text_input_field.h"

#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/text/text_input_tracker.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned Length(const char* text);
}

namespace nfs::frontend {
void NFS_THISCALL Flush_5247a0(void* self);

namespace {
using Notify = void NFS_THISCALL(void*, unsigned, void*, unsigned, unsigned);

Notify* NotificationSlot(BaseScreen* screen) {
    const unsigned table = static_cast<volatile BaseScreen*>(screen)->table;
    return *reinterpret_cast<Notify* volatile*>(
        table + 4u);
}
}  // namespace

void TextInputField::Initialize(BaseScreen* screen, void* textWidget,
                                unsigned modeWord, const char* text, int limit) {
    auto* const fields = static_cast<volatile TextInputField*>(this);
    fields->widget = textWidget;
    fields->owner = screen;
    fields->caretTick = 0;
    TextInputTracker::Global()->Setup(this, modeWord, text, limit);
}

void TextInputField::ReturnPressed() {
    auto* const tracker = TextInputTracker::Global();
    if (static_cast<volatile TextInputTracker*>(tracker)->mode == 6) {
        char* const text = tracker->EncodedText();
        if (::nfs::str::Length(text) == 0) {
            return;
        }
    }
    void* const input = static_cast<JoyInput* const volatile&>(CurrentJoyInputSlot());
    Flush_5247a0(input);
    Redraw(0);

    auto* const fields = static_cast<volatile TextInputField*>(this);
    void* const id = fields->widget;
    BaseScreen* const screen = fields->owner;
    Notify* const notify = NotificationSlot(screen);
    notify(screen, 0xda5b8712u, id, 0, 0);
    TextInputTracker::ResetGlobal();
    fields->owner->EndTextInput();
}

void TextInputField::EscapePressed() {
    TextInputTracker::Global()->RestoreSavedText();
    Redraw(0);

    auto* const fields = static_cast<volatile TextInputField*>(this);
    void* const id = fields->widget;
    BaseScreen* const screen = fields->owner;
    Notify* const notify = NotificationSlot(screen);
    notify(screen, 0xc9d30688u, id, 0, 0);
    TextInputTracker::ResetGlobal();
    fields->owner->EndTextInput();
}

void TextInputField::HandleMessage(unsigned message) {
    if (message == 0xc98356bau) {
        Redraw(1);
        return;
    }
    if (message == 0x0c407210u) {
        ReturnPressed();
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {
TextInputField* TextInputField::InitializeArguments(TextInputField* self,
                                                  const volatile InitializeParameters* arguments) {
    // Native captures the widget and limit first, then the screen; the text
    // and mode are still read after their respective preceding object stores.
    void* const widget = arguments->widget;
    const int limit = arguments->limit;
    BaseScreen* const screen = arguments->screen;
    auto* const fields = static_cast<volatile TextInputField*>(self);
    fields->widget = widget;
    const char* const text = arguments->text;
    fields->owner = screen;
    const unsigned modeWord = arguments->modeWord;
    fields->caretTick = 0;
    TextInputTracker::Global()->Setup(self, modeWord, text, limit);
    return self;
}
TextInputField* NFS_THISCALL TextInputField::InitializeStorage(TextInputField*, BaseScreen*,
                                                              void*, unsigned, const char*, int) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20\n\t"
        :: [body] "i"(&TextInputField::InitializeArguments) : "memory");
}
void NFS_THISCALL TextInputField::ReturnPressedStorage(TextInputField* self) {
    self->ReturnPressed();
}
void NFS_THISCALL TextInputField::EscapePressedStorage(TextInputField* self) {
    self->EscapePressed();
}
void NFS_THISCALL TextInputField::HandleMessageStorage(TextInputField*, unsigned) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tcmpl $0xc98356ba,%%eax\n\tjne 1f\n\t"
        // Redraw borrows this exact S4 byte after its text callbacks.
        "movl $1,4(%%esp)\n\tjmp %P[redraw]\n\t"
        "1: cmpl $0x0c407210,%%eax\n\tjne 2f\n\tcall %P[accept]\n\t"
        "2: ret $4\n\t"
        :: [redraw] "i"(&TextInputField::RedrawStorage),
           [accept] "i"(&TextInputField::ReturnPressedStorage) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057f330, nfs::frontend::TextInputField::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0057f330, nfs::frontend::TextInputField::InitializeStorage);
NFS_BIND_CODE(0x00599100, nfs::frontend::TextInputField::ReturnPressedStorage);
NFS_DIAGNOSTIC_CODE(0x00599100, nfs::frontend::TextInputField::ReturnPressedStorage);
NFS_BIND_CODE(0x005991b0, nfs::frontend::TextInputField::EscapePressedStorage);
NFS_DIAGNOSTIC_CODE(0x005991b0, nfs::frontend::TextInputField::EscapePressedStorage);
NFS_BIND_CODE(0x00599260, nfs::frontend::TextInputField::HandleMessageStorage);
NFS_DIAGNOSTIC_CODE(0x00599260, nfs::frontend::TextInputField::HandleMessageStorage);
