#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::input {

// Only the character-recognition prefix of the existing frontend object.
struct __attribute__((may_alias)) TypedSequenceState {
    unsigned char unk_00[8];
    unsigned char volatile recognitionEnabled;
    unsigned char unk_09[7];
    const char* volatile codes;
    unsigned volatile codeCount;
    unsigned char volatile characters[32];
    unsigned volatile written;
};
static_assert(offsetof(TypedSequenceState, recognitionEnabled) == 8);
static_assert(offsetof(TypedSequenceState, codes) == 0x10);
static_assert(offsetof(TypedSequenceState, codeCount) == 0x14);
static_assert(offsetof(TypedSequenceState, characters) == 0x18);
static_assert(offsetof(TypedSequenceState, written) == 0x38);
static_assert(sizeof(TypedSequenceState) == 0x3c);

// Ring publication and recognition of the configured typed-character codes.
class TypedCharacterSequences final {
public:
    static void NFS_THISCALL __attribute__((naked, noipa)) Feed(
        TypedSequenceState* state, char typed);

private:
    static bool MatchesSuffix(const TypedSequenceState* state,
                              const char* text, int length, unsigned start);
    static void __attribute__((noipa)) FeedIncoming(
        TypedSequenceState* state, volatile unsigned* typedAndIndex);
};

}  // namespace nfs::input
