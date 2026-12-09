#include "game/frontend/language/text_encoding.h"
#include "game/frontend/text/text_input_tracker.h"
#include "game/frontend/text/text_input_field.h"

#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/text/textinputtracker.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::str {
char* CopyN(char* destination, const char* source, unsigned count);
}

namespace nfs::frontend {
void MaskWithStars_5730a0(char* destination, int room, const unsigned short* source);

namespace {
alignas(4) constinit TextInputTracker textInputTracker{};

template <class T>
volatile T& ReadGlobal(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

void ZeroWords(void* destination, unsigned count) {
    using Word __attribute__((may_alias)) = unsigned;
    auto* const words = static_cast<volatile Word*>(destination);
    for (unsigned index = 0; index < count; ++index) {
        words[index] = 0;
    }
}

void* Converter() {
    return ReadGlobal<void*>(NFS_AT(bss_0091CF84));
}
}  // namespace

TextInputTracker* TextInputTracker::Global() {
    return &textInputTracker;
}

bool TextInputTracker::HandleKey(int key) {
    auto* const tracker = this;
    if (tracker->active == 0) {
        return false;
    }
    TextInputField* const input = tracker->currentField;
    if (input == nullptr) {
        return false;
    }
    const unsigned presses = tracker->keyPresses;
    tracker->keyPresses = presses + 1;
    if (key == 0xd) {
        if (presses != 0) {
            input->ReturnPressed();
        }
        return true;
    }
    if (key == 0x1b) {
        input->EscapePressed();
        return true;
    }
    if (key == 8) {
        int length = tracker->wideLength;
        if (length > 0 && length < static_cast<int>(kTextInputCapacity)) {
            --length;
            tracker->wideLength = length;
            tracker->wideText[length] = 0;
        }
        return true;
    }
    if (!tracker->AcceptsCharacter(key)) {
        return true;
    }
    const int length = tracker->wideLength;
    if (length >= 0 && length < tracker->lengthLimit &&
        length < static_cast<int>(kTextInputCapacity) - 1) {
        tracker->wideText[length] = static_cast<uint16_t>(key);
        tracker->wideLength = length + 1;
        tracker->wideText[length + 1] = 0;
    }
    return true;
}

void TextInputTracker::Initialize() {
    auto* const fields = static_cast<volatile TextInputTracker*>(this);
    fields->currentField = nullptr;
    fields->lengthLimit = 0;
    ZeroWords(wideText, 0x80);
    fields->wideLength = 0;
    ZeroWords(encodedText, 0x40);
    ZeroWords(savedText, 0x40);
    fields->active = 0;
}

void TextInputTracker::Reset() {
    auto* const fields = static_cast<volatile TextInputTracker*>(this);
    fields->active = 0;
    fields->currentField = nullptr;
    ZeroWords(wideText, 0x80);
    ZeroWords(encodedText, 0x40);
    ZeroWords(savedText, 0x40);
}

void TextInputTracker::ResetGlobal() {
    Global()->Reset();
}

bool TextInputTracker::AcceptsCharacter(int code) const {
    return AcceptsCharacterBorrowed(code);
}

bool TextInputTracker::AcceptsCharacterBorrowed(const volatile int& incomingCode) const {
    const auto* const fields = static_cast<const volatile TextInputTracker*>(this);
    if (fields->active == 0 || fields->currentField == nullptr) {
        return false;
    }
    const int code = incomingCode;
    if ((code >= 0x61 && code <= 0x7a) ||
        (code >= 0x41 && code <= 0x5a) ||
        (code >= 0x30 && code <= 0x39)) {
        return true;
    }
    const unsigned modeWord = fields->mode;
    if (modeWord == 4 && (code == 0x40 || code == 0x2e || code == 0x5f)) {
        return true;
    }
    if (modeWord == 5 &&
        (code == 0x20 || code == 0x2c || code == 0x40 || code == 0x2e)) {
        return true;
    }
    if (modeWord != 3 && modeWord != 0) {
        return false;
    }
    if (code >= 0xc0 && code <= 0xff) {
        return true;
    }
    using TableProbe = bool(unsigned);
    if (CodeAt<TableProbe>(0x0056c7f0u)(static_cast<unsigned>(code))) {
        return true;
    }
    return CodeAt<TableProbe>(0x0056c7c0u)(static_cast<unsigned>(code));
}

void TextInputTracker::Setup(TextInputField* field, unsigned modeWord,
                             const char* text, int limit) {
    auto* const fields = static_cast<volatile TextInputTracker*>(this);
    fields->currentField = field;
    fields->mode = modeWord;
    fields->lengthLimit = limit > 0x9b ? 0x9b : limit;

    FinishSetup(text);
}

void TextInputTracker::FinishSetup(const char* text) {
    auto* const fields = static_cast<volatile TextInputTracker*>(this);
    void* const converter = Converter();
    if (converter == nullptr) {
        CopyTextInput(wideText, text, kTextInputCapacity);
    } else {
        language::TextEncoding::WidenInput(converter, wideText, kTextInputCapacity,
                       reinterpret_cast<const unsigned char*>(text));
    }
    EncodeTextInput(Converter(), encodedText, sizeof encodedText, wideText);
    language::TextEncoding::SaveInput(Converter(), savedText, sizeof savedText, text);
    using WideLength = int(const void*);
    fields->wideLength = CodeAt<WideLength>(0x00461160u)(wideText);
    fields->keyPresses = 0;
    fields->active = 1;
}

int TextInputTracker::Encode() {
    return EncodeTextInput(Converter(), encodedText, sizeof encodedText, wideText);
}

char* TextInputTracker::EncodedText() {
    char* const buffer = encodedText;
    EncodeTextInput(Converter(), buffer, sizeof encodedText, wideText);
    return buffer;
}

char* TextInputTracker::GlobalEncodedText() {
    return Global()->EncodedText();
}

int TextInputTracker::RestoreSavedText() {
    void* const converter = Converter();
    if (converter == nullptr) {
        CopyTextInput(wideText, savedText, kTextInputCapacity);
    } else {
        language::TextEncoding::WidenInput(converter, wideText, kTextInputCapacity,
                       reinterpret_cast<const unsigned char*>(savedText));
    }
    return EncodeTextInput(Converter(), encodedText, sizeof encodedText, wideText);
}

void TextInputTracker::CopyDisplayText(char* destination, int room) {
    // Keep the accepted bounded-output policy before invoking the converter.
    if (room <= 0) {
        return;
    }
    const volatile DisplayParameters arguments{destination, room};
    CopyDisplayTextArguments(this, &arguments);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
TextInputTracker* NFS_THISCALL TextInputTracker::InitializeStorage(TextInputTracker* self) {
    self->Initialize();
    return self;
}
void NFS_THISCALL TextInputTracker::ResetStorage(TextInputTracker* self) { self->Reset(); }
int NFS_THISCALL TextInputTracker::EncodeStorage(TextInputTracker* self) { return self->Encode(); }
char* NFS_THISCALL TextInputTracker::EncodedTextStorage(TextInputTracker* self) { return self->EncodedText(); }
int NFS_THISCALL TextInputTracker::RestoreSavedTextStorage(TextInputTracker* self) {
    return self->RestoreSavedText();
}

bool TextInputTracker::AcceptsCharacterArguments(const TextInputTracker* self,
                                                const volatile int* code) {
    return self->AcceptsCharacterBorrowed(*code);
}
void TextInputTracker::SetupArguments(TextInputTracker* self, const volatile SetupParameters* arguments) {
    auto* const fields = static_cast<volatile TextInputTracker*>(self);
    // Original S4/S8 are held before the first store; S16 and S12 remain fresh.
    TextInputField* const field = arguments->field;
    const unsigned modeWord = arguments->modeWord;
    fields->currentField = field;
    const int limit = arguments->limit;
    const int cappedLimit = limit > 0x9b ? 0x9b : limit;
    fields->mode = modeWord;
    const char* const text = arguments->text;
    fields->lengthLimit = cappedLimit;
    self->FinishSetup(text);
}
void TextInputTracker::CopyDisplayTextArguments(TextInputTracker* self,
                                               const volatile DisplayParameters* arguments) {
    self->Encode();
    const bool masked = static_cast<volatile TextInputTracker*>(self)->mode == 5;
    // The converter and mode read precede both actual incoming argument reads.
    const int room = arguments->room;
    char* const destination = arguments->destination;
    // Keep the accepted bounded-output policy, now after the native late reads.
    if (room <= 0) return;
    if (masked) {
        MaskWithStars_5730a0(destination, room, self->wideText);
        return;
    }
    ::nfs::str::CopyN(destination, self->encodedText, static_cast<unsigned>(room));
}

bool NFS_THISCALL TextInputTracker::AcceptsCharacterStorage(const TextInputTracker*, int) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4\n\t"
        :: [body] "i"(&TextInputTracker::AcceptsCharacterArguments) : "memory");
}
void NFS_THISCALL TextInputTracker::SetupStorage(TextInputTracker*, TextInputField*,
                                                unsigned, const char*, int) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16\n\t"
        :: [body] "i"(&TextInputTracker::SetupArguments) : "memory");
}
void NFS_THISCALL TextInputTracker::CopyDisplayTextStorage(TextInputTracker*, char*, int) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8\n\t"
        :: [body] "i"(&TextInputTracker::CopyDisplayTextArguments) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056c770, nfs::frontend::TextInputTracker::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0056c770, nfs::frontend::TextInputTracker::InitializeStorage);
NFS_BIND_CODE(0x0056c820, nfs::frontend::TextInputTracker::AcceptsCharacterStorage);
NFS_DIAGNOSTIC_CODE(0x0056c820, nfs::frontend::TextInputTracker::AcceptsCharacterStorage);
NFS_BIND_CODE(0x0056c960, nfs::frontend::TextInputTracker::ResetStorage);
NFS_DIAGNOSTIC_CODE(0x0056c960, nfs::frontend::TextInputTracker::ResetStorage);
NFS_BIND_CODE(0x0056c9a0, nfs::frontend::TextInputTracker::ResetGlobal);
NFS_DIAGNOSTIC_CODE(0x0056c9a0, nfs::frontend::TextInputTracker::ResetGlobal);
NFS_BIND_CODE(0x0057f180, nfs::frontend::TextInputTracker::EncodeStorage);
NFS_DIAGNOSTIC_CODE(0x0057f180, nfs::frontend::TextInputTracker::EncodeStorage);
NFS_BIND_CODE(0x0057f1a0, nfs::frontend::TextInputTracker::EncodedTextStorage);
NFS_DIAGNOSTIC_CODE(0x0057f1a0, nfs::frontend::TextInputTracker::EncodedTextStorage);
NFS_BIND_CODE(0x0057f1d0, nfs::frontend::TextInputTracker::SetupStorage);
NFS_DIAGNOSTIC_CODE(0x0057f1d0, nfs::frontend::TextInputTracker::SetupStorage);
NFS_BIND_CODE(0x0057f280, nfs::frontend::TextInputTracker::CopyDisplayTextStorage);
NFS_DIAGNOSTIC_CODE(0x0057f280, nfs::frontend::TextInputTracker::CopyDisplayTextStorage);
NFS_BIND_CODE(0x0057f2e0, nfs::frontend::TextInputTracker::RestoreSavedTextStorage);
NFS_DIAGNOSTIC_CODE(0x0057f2e0, nfs::frontend::TextInputTracker::RestoreSavedTextStorage);
NFS_BIND_CODE(0x0057f370, nfs::frontend::TextInputTracker::GlobalEncodedText);
NFS_DIAGNOSTIC_CODE(0x0057f370, nfs::frontend::TextInputTracker::GlobalEncodedText);
