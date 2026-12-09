#include "game/containers/word_record_range.h"

namespace nfs::containers {
namespace {
using RawWord = unsigned __attribute__((may_alias));
static_assert(sizeof(RawWord) == 4);

// Volatile accesses retain the native read/store interleaving for aliases.
template <unsigned Words>
void CopyRecord(unsigned source, unsigned destination) {
    for (unsigned word = 0; word < Words; ++word) {
        *reinterpret_cast<volatile RawWord*>(destination + word * 4u) =
            *reinterpret_cast<const volatile RawWord*>(source + word * 4u);
    }
}
}  // namespace

template <unsigned Words>
unsigned* WordRecordRange<Words>::CopyForward(unsigned* first, unsigned* last,
                                             unsigned* destination) {
    unsigned source = reinterpret_cast<unsigned>(first);
    const unsigned finish = reinterpret_cast<unsigned>(last);
    unsigned output = reinterpret_cast<unsigned>(destination);
    while (source != finish) {
        if (output != 0) {
            CopyRecord<Words>(source, output);
        }
        source += kRecordBytes;
        output += kRecordBytes;
    }
    return reinterpret_cast<unsigned*>(output);
}

template <unsigned Words>
unsigned char* WordRecordRange<Words>::MoveBackward(
    unsigned char* first, unsigned char* last, unsigned char* destinationEnd) {
    const unsigned begin = reinterpret_cast<unsigned>(first);
    unsigned source = reinterpret_cast<unsigned>(last);
    unsigned output = reinterpret_cast<unsigned>(destinationEnd);
    while (source != begin) {
        source -= kRecordBytes;
        output -= kRecordBytes;
        CopyRecord<Words>(source, output);
    }
    return reinterpret_cast<unsigned char*>(output);
}

template unsigned* WordRecordRange<7>::CopyForward(unsigned*, unsigned*, unsigned*);
template unsigned* WordRecordRange<8>::CopyForward(unsigned*, unsigned*, unsigned*);
template unsigned char* WordRecordRange<7>::MoveBackward(
    unsigned char*, unsigned char*, unsigned char*);
template unsigned char* WordRecordRange<8>::MoveBackward(
    unsigned char*, unsigned char*, unsigned char*);
template unsigned char* WordRecordRange<10>::MoveBackward(
    unsigned char*, unsigned char*, unsigned char*);
template unsigned char* WordRecordRange<11>::MoveBackward(
    unsigned char*, unsigned char*, unsigned char*);
template unsigned char* WordRecordRange<12>::MoveBackward(
    unsigned char*, unsigned char*, unsigned char*);
}  // namespace nfs::containers
