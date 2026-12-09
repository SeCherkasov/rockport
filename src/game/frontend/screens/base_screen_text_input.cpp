#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/base_screen.h"

#include "core/original.h"
#include "game/frontend/text/text_input_tracker.h"
#include "game/frontend/text/text_input_field.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
void* SelectNodeOfKind2_5251e0(const char*, const void*);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
struct BeginInput {
    BaseScreen* screen;
    unsigned key;
    unsigned modeWord;
    const char* text;
    int limit;
    TextInputField* volatile record = nullptr;
    volatile bool armed = false;
};

void ReleasePendingInput(void* payload) {
    auto& input = *static_cast<BeginInput*>(payload);
    if (input.armed) {
        input.armed = false;
        using Release = void(void*, const void*, unsigned);
        ::nfs::memory::runtime::Release(input.record);
    }
}

void OpenInput(void* payload) {
    auto& input = *static_cast<BeginInput*>(payload);
    input.record = static_cast<TextInputField*>(::nfs::memory::runtime::Allocate(0xc));
    input.armed = true;
    auto* const fields = static_cast<volatile BaseScreen*>(input.screen);
    if (input.record != nullptr) {
        const char* const package = fields->packageName;
        void* const widget = SelectNodeOfKind2_5251e0(
            package, reinterpret_cast<const void*>(input.key));
        auto* const record = static_cast<volatile TextInputField*>(input.record);
        record->widget = widget;
        record->owner = input.screen;
        record->caretTick = 0;
        TextInputTracker::Global()->Setup(
            input.record, input.modeWord, input.text, input.limit);
    }
    fields->textInputRecord = input.record;
    TextInputTracker::Global()->SetActive(false);
    fields->textInputPhase = 1;
    input.armed = false;
}

}  // namespace

void BaseScreen::BeginTextInput(unsigned key, unsigned modeWord, const char* text,
                                unsigned unusedWord, int limit) {
    (void)unusedWord;
    BeginInput input{this, key, modeWord, text, limit};
    platform::RunWithRuntimeCleanup(OpenInput, ReleasePendingInput, &input);
}

void BaseScreen::EndTextInput() {
    auto* const fields = static_cast<volatile BaseScreen*>(this);
    void* const record = fields->textInputRecord;
    if (record != nullptr) {
        TextInputTracker::ResetGlobal();
        using Release = void(void*);
        CodeAt<Release>(0x00652b00u)(record);
    }
    fields->textInputRecord = nullptr;
    fields->textInputPhase = 0;
}

char* BaseScreen::GetEditedString() {
    if (static_cast<volatile BaseScreen*>(this)->textInputRecord == nullptr) {
        return nullptr;
    }
    return TextInputTracker::GlobalEncodedText();
}

bool BaseScreen::CheckKeyboard(unsigned key) {
    auto* const fields = static_cast<volatile BaseScreen*>(this);
    if (key == 0xc98356bau && fields->textInputRecord != nullptr) {
        const unsigned char phase = fields->textInputPhase;
        if (phase == 1) {
            fields->textInputPhase = 2;
            return true;
        }
        if (phase == 2) {
            fields->textInputPhase = 3;
            TextInputTracker::Global()->SetActive(true);
        }
    }
    void* const screen = fields->textInputRecord;
    if (screen == nullptr) {
        return false;
    }
    if (key == 0xd15c04ecu) {
        TextInputTracker::Global()->RestoreSavedText();
        TextInputTracker::ResetGlobal();
        void* const current = fields->textInputRecord;
        static_cast<TextInputField*>(current)->Redraw(1);
        EndTextInput();
        return false;
    }
    if (!TextInputTracker::Global()->HasActiveField()) {
        return true;
    }
    if (key == 0x911ab364u) {
        static_cast<TextInputField*>(screen)->EscapePressed();
        return true;
    }
    if (key == 0x406415e3u) {
        static_cast<TextInputField*>(screen)->ReturnPressed();
        return true;
    }
    static_cast<TextInputField*>(screen)->HandleMessage(key);
    return true;
}
}  // namespace nfs::frontend
