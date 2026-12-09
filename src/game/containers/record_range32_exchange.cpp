#include "game/containers/record_range32.h"

#include "core/hook.h"

namespace nfs::containers {

RawRecord32* RecordRange32::Exchange(RawRecord32* left, RawRecord32* right) {
    RawRecord32 held;
    for (unsigned word = 0; word != 8; ++word) {
        held.words[word] = left->words[word];
    }
    // This phase deliberately reads each right word immediately before its
    // left store: an overlapping prior store can change the next source word.
    for (unsigned word = 0; word != 8; ++word) {
        left->words[word] = right->words[word];
    }
    for (unsigned word = 0; word != 8; ++word) {
        right->words[word] = held.words[word];
    }
    return left;
}

template <unsigned Identity>
RawRecord32* RecordRange32Entries::Exchange(void* left, void* right) {
    return RecordRange32::Exchange(static_cast<RawRecord32*>(left),
                                   static_cast<RawRecord32*>(right));
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x0040fc40, nfs::containers::RecordRange32Entries::Exchange<0x0040fc40u>);
NFS_DIAGNOSTIC_CODE(0x0040fc40, nfs::containers::RecordRange32Entries::Exchange<0x0040fc40u>);
NFS_BIND_CODE(0x0041e6b0, nfs::containers::RecordRange32Entries::Exchange<0x0041e6b0u>);
NFS_DIAGNOSTIC_CODE(0x0041e6b0, nfs::containers::RecordRange32Entries::Exchange<0x0041e6b0u>);
