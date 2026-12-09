#include "game/runtime/locale/time_number_formatting.h"
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) TimeNumberArguments {
    int value;
    unsigned width;
    char** cursor;
    unsigned* remaining;
    int variable;
};
struct __attribute__((may_alias)) TimeDigitsArguments {
    int value;
    char** cursor;
    unsigned* remaining;
};
struct __attribute__((may_alias)) TimeNumberScratch {
    unsigned written;                     // EBP-04
};
struct __attribute__((may_alias)) TimeDigitsScratch {
    unsigned front;                       // EBP-0C
    unsigned char unk_04[3];
    unsigned char savedByte;              // EBP-05
    unsigned back;                        // EBP-04
};
static_assert(sizeof(TimeNumberArguments) == 20);
static_assert(offsetof(TimeNumberArguments, cursor) == 8);
static_assert(offsetof(TimeNumberArguments, remaining) == 12);
static_assert(sizeof(TimeDigitsArguments) == 12);
static_assert(sizeof(TimeNumberScratch) == 4);
static_assert(sizeof(TimeDigitsScratch) == 12);
static_assert(offsetof(TimeDigitsScratch, savedByte) == 7);
static_assert(offsetof(TimeDigitsScratch, back) == 8);

namespace {
using AliasWord = unsigned __attribute__((may_alias));
typedef char* AliasCursor __attribute__((may_alias));
volatile AliasWord& Room(unsigned* address) {
    return *reinterpret_cast<volatile AliasWord*>(address);
}
volatile AliasCursor& Cursor(char** address) {
    return *reinterpret_cast<volatile AliasCursor*>(address);
}
volatile unsigned char& Byte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
char* Text(unsigned address) { return reinterpret_cast<char*>(address); }

// Division is signed, including a negative remainder. The byte conversion
// retains its low bits, and address/count arithmetic wraps at 32 bits.
unsigned char LastDigit(int value) {
    return static_cast<unsigned char>(value % 10 + 0x30);
}
} // namespace

__attribute__((noipa)) unsigned TimeNumberFormatting::WriteIncoming(
    volatile TimeNumberScratch& frame, volatile TimeNumberArguments& input) {
    frame.written = 0;
    if (input.variable != 0) {
        unsigned* const remaining = input.remaining;
        char** const cursor = input.cursor;
        const int value = input.value;
        return WriteUnpadded(value, cursor, remaining);
    }
    unsigned* const available = input.remaining;
    const unsigned width = input.width;
    if (width >= Room(available)) {
        unsigned* const destination = input.remaining;
        Room(destination) = 0;
        return Address(destination);
    }
    input.width = input.width - 1u;
    while (input.width + 1u != 0) {
        const unsigned char digit = LastDigit(input.value);
        const unsigned cursor = Address(Cursor(input.cursor));
        const unsigned position = input.width;
        Byte(cursor + position) = digit;
        // The byte above can overwrite a formal, count or scratch field.
        input.value = input.value / 10;
        frame.written = frame.written + 1u;
        input.width = input.width - 1u;
    }
    const unsigned cursor = Address(Cursor(input.cursor));
    const unsigned next = cursor + frame.written;
    Cursor(input.cursor) = Text(next);
    unsigned* const remaining = input.remaining;
    const unsigned count = Room(remaining);
    const unsigned left = count - frame.written;
    Room(input.remaining) = left;
    return Address(remaining);
}

__attribute__((noipa)) unsigned TimeNumberFormatting::WriteDigitsIncoming(
    volatile TimeDigitsScratch& frame, volatile TimeDigitsArguments& input) {
    frame.back = Address(Cursor(input.cursor));
    if (Room(input.remaining) > 1u) {
        for (;;) {
            const unsigned char digit = LastDigit(input.value);
            Byte(frame.back) = digit;
            frame.back = frame.back + 1u;
            const unsigned left = Room(input.remaining) - 1u;
            Room(input.remaining) = left;
            input.value = input.value / 10;
            if (input.value <= 0 || Room(input.remaining) <= 1u) break;
        }
    }
    frame.front = Address(Cursor(input.cursor));
    const unsigned reply = frame.back;
    Cursor(input.cursor) = Text(reply);
    frame.back = frame.back - 1u;
    unsigned char lastByte;
    // The native do-while also swaps once when no digit was produced.
    do {
        frame.savedByte = Byte(frame.back);
        const unsigned back = frame.back;
        const unsigned front = frame.front;
        const unsigned char firstByte = Byte(front);
        Byte(back) = firstByte;
        frame.back = frame.back - 1u;
        const unsigned destination = frame.front;
        lastByte = frame.savedByte;
        Byte(destination) = lastByte;
        frame.front = frame.front + 1u;
    } while (frame.front < frame.back);
    // Native changes only AL during the reversal, retaining the end address
    // in EAX's upper three bytes. Existing typed callers ignore this reply.
    return (reply & 0xffffff00u) | lastByte;
}
} // namespace nfs::runtime
