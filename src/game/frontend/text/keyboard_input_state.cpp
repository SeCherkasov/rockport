#include "game/frontend/text/fekeyboard.h"

#include <bit>
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Dispatch_4ae8f0(void*, int);

const unsigned char* FEKeyboard::BeginCursorMove(const volatile int& delta) {
    auto* const fields = static_cast<volatile FEKeyboard*>(this);
    const unsigned previous = std::bit_cast<unsigned>(fields->caretOffset);
    const unsigned step = std::bit_cast<unsigned>(delta);
    const unsigned moved = previous + step;
    fields->allTextSelected = 0;
    fields->caretOffset = std::bit_cast<int>(moved);
    if (std::bit_cast<int>(moved) < 0) fields->caretOffset = 0;
    return reinterpret_cast<const unsigned char*>(fields->inputText);
}

unsigned long long FEKeyboard::InspectCursorBound(const unsigned char* heldText) {
    unsigned length = 0;
    // A byte walk, with the buffer held before the native saved-ESI write.
    // Volatile reads also prevent replacing this native loop by strlen.
    const auto* const text = static_cast<const volatile unsigned char*>(heldText);
    while (text[length] != 0) ++length;
    auto* const fields = static_cast<volatile FEKeyboard*>(this);
    const int currentCaret = fields->caretOffset;
    const bool clamp = currentCaret >= std::bit_cast<int>(length);
    // Hold the decision across the actual saved-ESI pop. The entry, not this
    // private helper, publishes the bound after restoring that native home.
    return static_cast<unsigned long long>(length) |
           (static_cast<unsigned long long>(clamp) << 32);
}

unsigned FEKeyboard::ChangeCapsLock() {
    auto* const fields = static_cast<volatile FEKeyboard*>(this);
    const unsigned mode = fields->textMode;
    if (mode == 5u) return mode;
    const unsigned char caps = fields->capsLockActive;
    fields->capsLockActive = static_cast<unsigned char>(caps ^ 1u);
    fields->shiftActive = 0;
    if (mode == 3u) {
        fields->capsLockActive = 1;
        fields->shiftActive = 0;
    }
    return mode;
}

void FEKeyboard::ChangeLayoutModifier(volatile unsigned& soundArgument) {
    auto* const fields = static_cast<volatile FEKeyboard*>(this);
    // Its precise character-set meaning is not established: retain field_3b.
    const unsigned char previous = fields->field_3b;
    const unsigned mode = fields->textMode;
    fields->field_3b = static_cast<unsigned char>(previous ^ 1u);
    if (mode == 0u) {
        void* const mixer = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
        soundArgument = 0x2eu;
        Dispatch_4ae8f0(mixer, 0x2e);
    } else {
        fields->field_3b = 0;
    }
}
}  // namespace nfs::frontend
