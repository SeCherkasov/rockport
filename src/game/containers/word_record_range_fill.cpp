#include "game/containers/word_record_range.h"

namespace nfs::containers {
namespace {
using RawWord = unsigned __attribute__((may_alias));
}

template <unsigned Words>
__attribute__((noipa))
unsigned char* WordRecordRange<Words>::FillIncoming(
    volatile WordRecordFillArguments* incoming) {
    unsigned cursor = incoming->first;
    const unsigned finish = incoming->last;
    if (cursor == finish) {
        return reinterpret_cast<unsigned char*>(cursor);
    }
    const unsigned value = incoming->value;
    do {
        for (unsigned word = 0; word != Words; ++word) {
            *reinterpret_cast<volatile RawWord*>(cursor + word * 4u) =
                *reinterpret_cast<const volatile RawWord*>(value + word * 4u);
        }
        cursor += kRecordBytes;
    } while (cursor != finish);
    return reinterpret_cast<unsigned char*>(cursor);
}

template <unsigned Words>
unsigned char* WordRecordRange<Words>::Fill(unsigned char* first,
    unsigned char* last, const void* value) {
    WordRecordFillArguments incoming{reinterpret_cast<unsigned>(first),
        reinterpret_cast<unsigned>(last), reinterpret_cast<unsigned>(value)};
    return FillIncoming(&incoming);
}

template unsigned char* WordRecordRange<7>::Fill(unsigned char*, unsigned char*, const void*);
template unsigned char* WordRecordRange<8>::Fill(unsigned char*, unsigned char*, const void*);
template unsigned char* WordRecordRange<7>::FillIncoming(volatile WordRecordFillArguments*);
template unsigned char* WordRecordRange<8>::FillIncoming(volatile WordRecordFillArguments*);
}  // namespace nfs::containers
