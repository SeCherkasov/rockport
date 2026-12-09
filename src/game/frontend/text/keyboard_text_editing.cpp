#include "game/frontend/text/keyboard_text_editing.h"

#include <bit>
#include "game/string/string.h"

namespace nfs::frontend {
extern "C" unsigned NFS_THISCALL KeyboardEditKeypadReply(FEKeyboard*);
namespace {
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
volatile unsigned char& Byte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
unsigned TextLength(volatile FEKeyboard* fields, volatile KeyboardEditArgument& argument) {
    const char* const text = fields->inputText;
    argument.source = Address(text);
    return str::Length(text);
}
}  // namespace

void FEKeyboard::ClearSelectionForEditing(unsigned char heldSelection) {
    if (heldSelection == 0) return;
    auto* const fields = static_cast<volatile FEKeyboard*>(this);
    const unsigned text = Address(fields->inputText);
    fields->allTextSelected = 0;
    Byte(text) = 0;
    fields->caretOffset = 0;
}

unsigned FEKeyboard::InsertCharacterBorrowed(
    unsigned char heldByte, volatile KeyboardEditArgument& argument) {
    auto* const fields = static_cast<volatile FEKeyboard*>(this);
    ClearSelectionForEditing(fields->allTextSelected);
    unsigned reply = TextLength(fields, argument);
    const int limit = fields->characterLimit;
    if (std::bit_cast<int>(reply) < limit) {
        const int initialCaret = fields->caretOffset;
        if (initialCaret < 0x9a) {
            unsigned index = 0x9a;
            for (;;) {
                const unsigned destination = Address(fields->inputText) + index;
                const unsigned char character = Byte(destination - 1u);
                Byte(destination) = character;
                const int caret = fields->caretOffset;
                --index;
                if (std::bit_cast<int>(index) <= caret) break;
            }
        }
        // Re-read the caret before the buffer, then fetch the buffer again for
        // its terminator: either byte store can alias keyboard fields.
        const unsigned insertion = std::bit_cast<unsigned>(fields->caretOffset);
        const unsigned destination = Address(fields->inputText);
        Byte(destination + insertion) = heldByte;
        Byte(Address(fields->inputText) + 0x9bu) = 0;
        const unsigned moved = std::bit_cast<unsigned>(fields->caretOffset) + 1u;
        fields->caretOffset = std::bit_cast<int>(moved);
        const int currentLimit = fields->characterLimit;
        if (std::bit_cast<int>(moved) > currentLimit) fields->caretOffset = currentLimit;
        reply = PublishFittedText(this);
    }

    // Native overwrites only AL with the late shift flag before deciding
    // whether to refresh the keypad. Keep the rest of the last physical reply.
    const unsigned char shift = fields->shiftActive;
    reply = (reply & 0xffffff00u) | shift;
    if (shift != 0 && heldByte != 0x20) {
        fields->shiftActive = static_cast<unsigned char>(shift ^ 1u);
        if (fields->textMode == 3u) fields->shiftActive = 0;
        reply = KeyboardEditKeypadReply(this);
    }
    return reply;
}

void FEKeyboard::EraseCharacterBorrowed(
    unsigned char heldSelection, volatile KeyboardEditArgument& argument) {
    ClearSelectionForEditing(heldSelection);
    auto* const fields = static_cast<volatile FEKeyboard*>(this);
    const int length = std::bit_cast<int>(TextLength(fields, argument));
    if (length <= 0) return;
    const int caret = fields->caretOffset;
    if (caret <= 0) return;
    unsigned index = std::bit_cast<unsigned>(caret) - 1u;
    if (std::bit_cast<int>(index) < length) {
        for (;;) {
            const unsigned destination = Address(fields->inputText) + index;
            const unsigned char character = Byte(destination + 1u);
            ++index;
            const bool more = std::bit_cast<int>(index) < length;
            Byte(destination) = character;
            if (!more) break;
        }
    }
    Byte(Address(fields->inputText) + std::bit_cast<unsigned>(length) - 1u) = 0;
    fields->caretOffset = std::bit_cast<int>(
        std::bit_cast<unsigned>(fields->caretOffset) - 1u);
}
}  // namespace nfs::frontend
