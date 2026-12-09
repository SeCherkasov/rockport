#include "game/containers/word_range.h"
#include "game/memory/byte_memory.h"

namespace nfs::containers {
int WordDistance(const void* first, const void* last) {
    const unsigned delta = reinterpret_cast<unsigned>(first) -
                           reinterpret_cast<unsigned>(last);
    return __builtin_bit_cast(int, delta) >> 2;
}

unsigned* FindWord(unsigned* first, unsigned* last, const unsigned* value) {
    if (first == last) return first;
    using Word = unsigned __attribute__((may_alias));
    const unsigned wanted = *reinterpret_cast<const volatile Word*>(value);
    while (*reinterpret_cast<const volatile Word*>(first) != wanted) {
        first = reinterpret_cast<unsigned*>(reinterpret_cast<unsigned>(first) + 4u);
        if (first == last) break;
    }
    return first;
}

unsigned* CopyWords(unsigned* first, unsigned* last, unsigned* dest) {
    using Word = unsigned __attribute__((may_alias));
    unsigned source = reinterpret_cast<unsigned>(first);
    const unsigned finish = reinterpret_cast<unsigned>(last);
    unsigned output = reinterpret_cast<unsigned>(dest);
    while (source != finish) {
        if (output != 0u) {
            *reinterpret_cast<volatile Word*>(output) =
                *reinterpret_cast<const volatile Word*>(source);
        }
        source += 4u;
        output += 4u;
    }
    return reinterpret_cast<unsigned*>(output);
}
unsigned* FillWords(unsigned* destination, unsigned count, const unsigned* value) {
    if (count == 0) {
        return nullptr;
    }
    do {
        if (destination != nullptr) {
            *static_cast<volatile unsigned*>(destination) =
                *static_cast<const volatile unsigned*>(value);
        }
        destination = reinterpret_cast<unsigned*>(
            reinterpret_cast<unsigned>(destination) + 4u);
    } while (--count != 0);
    return destination;
}

unsigned* FillWordRange(unsigned* first, unsigned* last, const unsigned* value) {
    using Word = unsigned __attribute__((may_alias));
    if (first == last) {
        return first;
    }
    do {
        *reinterpret_cast<volatile Word*>(first) =
            *reinterpret_cast<const volatile Word*>(value);
        first = reinterpret_cast<unsigned*>(reinterpret_cast<unsigned>(first) + 4u);
    } while (first != last);
    return first;
}

void* MoveWordsForward(const void* first, const void* last, void* destination) {
    const unsigned delta = reinterpret_cast<unsigned>(last) -
                           reinterpret_cast<unsigned>(first);
    const unsigned words = static_cast<unsigned>(__builtin_bit_cast(int, delta) >> 2);
    const unsigned bytes = words << 2;
    void* const copied = memory::Copy(destination, first, bytes);
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(copied) + bytes);
}

void* MoveWordsBackward(const unsigned* first, const unsigned* last,
                        unsigned char* destinationEnd) {
    const unsigned delta = reinterpret_cast<unsigned>(last) -
                           reinterpret_cast<unsigned>(first);
    const unsigned words = static_cast<unsigned>(__builtin_bit_cast(int, delta) >> 2);
    const unsigned bytes = words << 2;
    void* destination = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(destinationEnd) - bytes);
    return memory::Copy(destination, first, bytes);
}
}  // namespace nfs::containers
