#include "game/containers/pair_sequence.h"
#include "game/containers/sorted_pair_lookup.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

// 0x004CC9E0, 102 bytes. Takes one entry out of a sorted vector of
// (key, value) pairs (begin +0x4, end +0x8): the lower bound for
// (key, 0) (0x004C9990, cdecl, answer through its first argument) that
// holds exactly `key` has its value remembered and is erased (0x004CB560,
// thiscall, `ret 0x8`: answer slot, position); the value is the answer, 0
// when there is no such entry. Thiscall, `ret 0x4`.


unsigned NFS_THISCALL Take_4cc9e0(void* self, unsigned key) {
    void* const end = At<void*>(self, 0x8);
    const unsigned pair[2] = {key, 0u};
    unsigned* position = nullptr;
    ::nfs::containers::SortedPairLookup::LowerBoundTo(
        &position, At<void*>(self, 0x4), end, pair);
    if (position == end || position[0] != key) {
        return 0u;
    }
    const unsigned value = position[1];
    ::nfs::containers::PairSequence::EraseAt(
        reinterpret_cast<::nfs::containers::PairSequenceState*>(self),
        &position, position);
    return value;
}


}  // namespace nfs::audio

NFS_BIND_CODE(0x004cc9e0, nfs::audio::Take_4cc9e0);
NFS_DIAGNOSTIC_CODE(0x004cc9e0, nfs::audio::Take_4cc9e0);
