#include "game/input/diagnostics/configuration_text.h"

#include <bit>

#include "game/runtime/thread_record.h"

namespace nfs::input {
namespace {

using AliasWord = unsigned __attribute__((may_alias));

unsigned char ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}

int FoldAscii(unsigned char byte) {
    const int value = std::bit_cast<signed char>(byte);
    return value >= 'A' && value <= 'Z' ? value + 0x20 : value;
}

unsigned TextLength(unsigned address) {
    const unsigned begin = address;
    while (ReadByte(address) != 0u) {
        ++address;
    }
    return address - begin;
}

struct DelimiterSet {
    unsigned char bits[32];

    void Clear() {
        for (unsigned index = 0u; index != 32u; ++index) {
            bits[index] = 0u;
        }
    }

    void Include(unsigned address) {
        const unsigned index = ReadByte(address) >> 3u;
        const unsigned mask = 1u << (ReadByte(address) & 7u);
        const unsigned char previous = bits[index];
        const unsigned destination = ReadByte(address) >> 3u;
        bits[destination] = static_cast<unsigned char>(previous | mask);
    }

    bool Contains(unsigned address) const {
        const unsigned char flags = bits[ReadByte(address) >> 3u];
        const unsigned mask = 1u << (ReadByte(address) & 7u);
        return (flags & mask) != 0u;
    }
};

}  // namespace

int ConfigurationText::CommonPrefix(const signed char* first,
                                     const signed char* second) {
    unsigned firstAddress = reinterpret_cast<unsigned>(first);
    unsigned secondAddress = reinterpret_cast<unsigned>(second);
    unsigned count = 0u;
    if (ReadByte(firstAddress) == 0u) {
        return 0;
    }
    do {
        const unsigned char other = ReadByte(secondAddress);
        if (other == 0u) {
            break;
        }
        const int value = FoldAscii(ReadByte(firstAddress));
        if (value != FoldAscii(other)) {
            break;
        }
        ++count;
        ++firstAddress;
        ++secondAddress;
    } while (ReadByte(firstAddress) != 0u);
    return std::bit_cast<int>(count);
}

void ConfigurationText::CopyLower(const char* source, char* destination,
                                   unsigned capacity) {
    unsigned input = reinterpret_cast<unsigned>(source);
    unsigned output = reinterpret_cast<unsigned>(destination);
    const unsigned length = TextLength(input);
    unsigned count = static_cast<const volatile unsigned&>(capacity) - 1u;
    if (length < count) {
        count = TextLength(input);
    }
    const unsigned total = count + 1u;
    unsigned remaining = total;
    do {
        const int value = FoldAscii(ReadByte(input));
        *reinterpret_cast<volatile unsigned char*>(output) =
            static_cast<unsigned char>(value);
        ++input;
        ++output;
        --remaining;
    } while (remaining != 0u);
    const unsigned terminator = reinterpret_cast<unsigned>(destination) + total;
    *reinterpret_cast<volatile unsigned char*>(terminator) = 0u;
}

char* ConfigurationText::NextToken(char* text, const char* separators) {
    return NextTokenFromArgument(text, separators);
}

char* ConfigurationText::NextTokenFromArgument(char*& text,
                                               const char* separators) {
    const unsigned record =
        reinterpret_cast<unsigned>(runtime::ThreadRecord::Current());
    auto* const savedCursor = reinterpret_cast<volatile AliasWord*>(record + 0x18u);
    DelimiterSet delimiters;
    delimiters.Clear();
    unsigned mark = reinterpret_cast<unsigned>(separators);
    for (;;) {
        delimiters.Include(mark);
        const unsigned char byte = ReadByte(mark);
        ++mark;
        if (byte == 0u) {
            break;
        }
    }

    unsigned cursor;
    if (static_cast<char* volatile&>(text) != nullptr) {
        cursor = reinterpret_cast<unsigned>(static_cast<char* volatile&>(text));
    } else {
        cursor = *savedCursor;
    }
    while (delimiters.Contains(cursor) && ReadByte(cursor) != 0u) {
        ++cursor;
    }

    // The physical entry passes its actual argument cell, which the source
    // text or the runtime cursor may alias.
    static_cast<char* volatile&>(text) = reinterpret_cast<char*>(cursor);
    while (ReadByte(cursor) != 0u) {
        if (delimiters.Contains(cursor)) {
            *reinterpret_cast<volatile unsigned char*>(cursor) = 0u;
            ++cursor;
            break;
        }
        ++cursor;
    }
    *savedCursor = cursor;
    if (static_cast<char* volatile&>(text) == reinterpret_cast<char*>(cursor)) {
        return nullptr;
    }
    return static_cast<char* volatile&>(text);
}

}  // namespace nfs::input
