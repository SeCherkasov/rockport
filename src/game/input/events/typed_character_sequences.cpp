#include "game/input/events/typed_character_sequences.h"
#include "game/string/string.h"

namespace nfs::frontend {
// Existing activation entry; ownership of effects and code rows stays there.
void NFS_THISCALL EasterEggs_ActivateEasterEgg(void* self, unsigned row);
}

namespace nfs::input {

bool TypedCharacterSequences::MatchesSuffix(
    const TypedSequenceState* state, const char* text, int length, unsigned start) {
    for (int matched = 0; matched < length; ++matched) {
        const auto* const source = reinterpret_cast<const volatile unsigned char*>(
            reinterpret_cast<unsigned>(text) + static_cast<unsigned>(matched));
        const unsigned char expected = *source;
        const unsigned slot = (start + static_cast<unsigned>(matched)) & 31u;
        if (expected != state->characters[slot]) return false;
    }
    return true;
}

void TypedCharacterSequences::FeedIncoming(
    TypedSequenceState* state, volatile unsigned* typedAndIndex) {
    if (state->recognitionEnabled == 0) return;

    const unsigned slot = state->written & 31u;
    const unsigned char typed =
        *reinterpret_cast<const volatile unsigned char*>(typedAndIndex);
    state->characters[slot] = typed;
    const unsigned written = state->written;
    const unsigned count = state->codeCount;
    state->written = written + 1u;
    // Native reuses the original character word as its row index. Activation
    // can change that same cell; it is read again for activation and advance.
    *typedAndIndex = 0;
    if (count == 0) return;

    unsigned offset = 0;
    for (;;) {
        const char* const codes = state->codes;
        const char* const text = reinterpret_cast<const char*>(
            reinterpret_cast<unsigned>(codes) + offset);
        const int length = __builtin_bit_cast(int, ::nfs::str::Length(text));
        const unsigned currentWritten = state->written;
        if (currentWritten >= static_cast<unsigned>(length) &&
            MatchesSuffix(state, text, length,
                          currentWritten - static_cast<unsigned>(length))) {
            const unsigned row = *typedAndIndex;
            ::nfs::frontend::EasterEggs_ActivateEasterEgg(state, row);
        }
        const unsigned next = *typedAndIndex + 1u;
        offset += 0x34u;
        const unsigned currentCount = state->codeCount;
        *typedAndIndex = next;
        if (next >= currentCount) break;
    }
}

}  // namespace nfs::input
