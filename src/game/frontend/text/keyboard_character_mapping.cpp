#include "game/frontend/text/fekeyboard.h"

#include <array>

namespace nfs::frontend {
extern "C" unsigned NFS_STDCALL KeyboardCharacterPunctuationReply(unsigned);
extern "C" unsigned NFS_STDCALL KeyboardCharacterSubsetReply(unsigned);
extern "C" unsigned NFS_STDCALL KeyboardCharacterExtraPunctuationReply(unsigned);
extern "C" unsigned NFS_STDCALL KeyboardCharacterSeparatorReply(unsigned);
namespace {
constexpr unsigned kKeysPerRow = 45;
constexpr unsigned kRowsPerPage = 2;
constexpr unsigned kPrimaryPages = 7;
constexpr unsigned kKeysPerPage = kRowsPerPage * kKeysPerRow;
constexpr unsigned kAccentOffset = kPrimaryPages * kKeysPerPage;

using KeyRow = std::array<unsigned char, kKeysPerRow>;
constexpr char kPlainKeys[] = "1234567890'_-.@abcdefghijklm?!nopqrstuvwxyz,&";
constexpr char kShiftedKeys[] = "/\\|`~#%+*=\":;()ABCDEFGHIJKLM<>NOPQRSTUVWXYZ[]";
static_assert(sizeof(kPlainKeys) == kKeysPerRow + 1);
static_assert(sizeof(kShiftedKeys) == kKeysPerRow + 1);

// These two rows use the original single-byte character codes. A zero
// slot means that this key has no accented character.
constexpr KeyRow kAccentKeys = {
    0xfa, 0xf9, 0xfb, 0xfc, 0xdf, 0xa1, 0xbf, 0, 0, 0, 0, 0, 0, 0, 0,
    0xe1, 0xe0, 0xe2, 0xe5, 0xe4, 0xe6, 0xe7, 0xe9, 0xe8, 0xea, 0xeb, 0, 0, 0, 0,
    0xed, 0xec, 0xee, 0xef, 0xf1, 0xf8, 0xf3, 0xf2, 0xf4, 0xf6, 0x9c, 0, 0, 0, 0,
};
constexpr KeyRow kShiftedAccentKeys = {
    0xda, 0xd9, 0xdb, 0xdc, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0xc1, 0xc0, 0xc2, 0xc5, 0xc4, 0xc6, 0xc7, 0xc9, 0xc8, 0xca, 0xcb, 0, 0, 0, 0,
    0xcd, 0xcc, 0xce, 0xcf, 0xd1, 0xd8, 0xd3, 0xd2, 0xd4, 0xd6, 0, 0, 0, 0, 0,
};

// Retail 56A2A2 reads the seven primary pages from 89F3D0; the alternate
// branches 56A2CE/56A2E9 use the accent page at the 89F646 alias.
constexpr auto kKeyboardCharacters = [] {
    std::array<unsigned char, kAccentOffset + kKeysPerPage> keys{};
    for (unsigned slot = 0; slot != kKeysPerRow; ++slot) {
        for (unsigned page = 0; page != kPrimaryPages; ++page) {
            const unsigned offset = page * kKeysPerPage + slot;
            keys[offset] = static_cast<unsigned char>(kPlainKeys[slot]);
            keys[offset + kKeysPerRow] = static_cast<unsigned char>(kShiftedKeys[slot]);
        }
        keys[kAccentOffset + slot] = kAccentKeys[slot];
        keys[kAccentOffset + kKeysPerRow + slot] = kShiftedAccentKeys[slot];
    }
    return keys;
}();

unsigned char ReadCharacter(unsigned offset) {
    return static_cast<const volatile unsigned char*>(kKeyboardCharacters.data())[offset];
}
void ReplaceSlotByte(volatile unsigned& slot, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(&slot) = value;
}
unsigned WithAnswer(unsigned reply, unsigned char answer) { return (reply & 0xffffff00u) | answer; }
unsigned TestPunctuation(unsigned word, volatile unsigned& packet) {
    packet = word;
    return KeyboardCharacterPunctuationReply(word);
}
unsigned TestSubset(unsigned word, volatile unsigned& packet) {
    packet = word;
    return KeyboardCharacterSubsetReply(word);
}
unsigned TestExtraPunctuation(unsigned word, volatile unsigned& packet) {
    packet = word;
    return KeyboardCharacterExtraPunctuationReply(word);
}
unsigned TestSeparator(unsigned word, volatile unsigned& packet) {
    packet = word;
    return KeyboardCharacterSeparatorReply(word);
}
}  // namespace

int NFS_THISCALL FEKeyboard::FindKeySlot(FEKeyboard* self, const void* key) {
    auto* const fields = static_cast<volatile FEKeyboard*>(self);
    for (unsigned slot = 0; slot != kKeysPerRow; ++slot)
        if (fields->field_1b0[slot] == key) return static_cast<int>(slot);
    return -1;
}

unsigned FEKeyboard::DecodeKeyCharacterBorrowed(unsigned heldSlot, unsigned heldPage,
    unsigned heldRow, unsigned heldCaps, const volatile unsigned char& savedShift,
    volatile unsigned& originalSlot, volatile unsigned& predicateArgument) {
    auto* const fields = static_cast<volatile FEKeyboard*>(this);
    unsigned char answer = ReadCharacter(heldRow + heldSlot);
    const unsigned mode = fields->textMode;
    // This is the actual incoming word, distinct from the held table index.
    ReplaceSlotByte(originalSlot, answer);
    if (mode == 0u && fields->field_3b != 0) {
        const unsigned shift = savedShift;
        const unsigned flip = shift != 0 ? (heldCaps == 0) : (heldCaps != 0);
        return ReadCharacter(kAccentOffset + flip * kKeysPerRow + heldSlot);
    }
    if (mode >= 1u && mode <= 3u) {
        const unsigned word = originalSlot;
        const unsigned reply = TestPunctuation(word, predicateArgument);
        return WithAnswer(reply, static_cast<unsigned char>(reply) != 0 ? 0 : answer);
    }
    if (mode == 4u) {
        unsigned word = originalSlot;
        unsigned reply = TestSeparator(word, predicateArgument);
        bool useUnshifted = static_cast<unsigned char>(reply) != 0;
        if (!useUnshifted) {
            reply = TestExtraPunctuation(word, predicateArgument);
            useUnshifted = static_cast<unsigned char>(reply) != 0;
        }
        if (useUnshifted) {
            answer = ReadCharacter(heldPage * kKeysPerPage + heldSlot);
            ReplaceSlotByte(originalSlot, answer);
            word = originalSlot;
        }
        reply = TestSubset(word, predicateArgument);
        return WithAnswer(reply, static_cast<unsigned char>(reply) != 0 ? 0 : answer);
    }
    if (mode == 5u) {
        const unsigned word = originalSlot;
        unsigned reply = TestExtraPunctuation(word, predicateArgument);
        if (static_cast<unsigned char>(reply) != 0) {
            answer = ReadCharacter(heldPage * kKeysPerPage + heldSlot);
            return WithAnswer(reply, answer);
        }
        reply = TestPunctuation(word, predicateArgument);
        return WithAnswer(reply, static_cast<unsigned char>(reply) != 0 ? 0 : answer);
    }
    return WithAnswer(mode, answer);
}
}  // namespace nfs::frontend
