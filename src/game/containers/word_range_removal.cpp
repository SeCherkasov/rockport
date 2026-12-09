#include "game/containers/word_range.h"

namespace nfs::containers {
unsigned* CopyWordsExcept(const unsigned* first, const unsigned* last,
                          unsigned* destination, const unsigned* excludedValue) {
    for (; first != last; ++first) {
        const unsigned item = *static_cast<const volatile unsigned*>(first);
        const unsigned excluded =
            *static_cast<const volatile unsigned*>(excludedValue);
        if (item != excluded) {
            *static_cast<volatile unsigned*>(destination) = item;
            ++destination;
        }
    }
    return destination;
}

unsigned* RemoveWords(unsigned* first, unsigned* last, const unsigned* value) {
    if (first == last) return first;
    const unsigned key = *static_cast<const volatile unsigned*>(value);
    while (*static_cast<const volatile unsigned*>(first) != key) {
        ++first;
        if (first == last) return first;
    }
    return CopyWordsExcept(first + 1, last, first, value);
}
}  // namespace nfs::containers
