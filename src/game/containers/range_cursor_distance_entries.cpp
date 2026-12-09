#include "game/containers/word_range.h"
#include "game/containers/pair_range.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::containers {
namespace {
using Word = unsigned __attribute__((may_alias));
// Native cursors borrow one address word; no surrounding object is assumed.
struct CursorWord {
    unsigned address;
};
static_assert(sizeof(CursorWord) == 4);

int NFS_THISCALL PairDistanceNative(const CursorWord* self, const CursorWord* other)
    __attribute__((force_align_arg_pointer, no_icf,
                   optimize("no-optimize-sibling-calls")));
int NFS_THISCALL PairDistanceNative(const CursorWord* self, const CursorWord* other) {
    const unsigned first = *reinterpret_cast<const volatile Word*>(self);
    const unsigned last = *reinterpret_cast<const volatile Word*>(other);
    return PairRange::Distance(reinterpret_cast<void*>(first), reinterpret_cast<void*>(last));
}

int NFS_THISCALL WordDistanceNative(const CursorWord* self, const CursorWord* other)
    __attribute__((force_align_arg_pointer, no_icf,
                   optimize("no-optimize-sibling-calls")));
int NFS_THISCALL WordDistanceNative(const CursorWord* self, const CursorWord* other) {
    const unsigned first = *reinterpret_cast<const volatile Word*>(self);
    const unsigned last = *reinterpret_cast<const volatile Word*>(other);
    return WordDistance(reinterpret_cast<void*>(first), reinterpret_cast<void*>(last));
}
}  // namespace
}  // namespace nfs::containers

NFS_BIND_CODE(0x004b79a0, nfs::containers::PairDistanceNative);
NFS_DIAGNOSTIC_CODE(0x004b79a0, nfs::containers::PairDistanceNative);
NFS_BIND_CODE(0x004b7a10, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x004b7a10, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0040de20, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0040de20, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0040de50, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0040de50, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0040de60, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0040de60, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0040de90, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0040de90, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0040dec0, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0040dec0, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0040def0, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0040def0, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0040df00, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0040df00, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0041c9a0, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0041c9a0, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0041c9d0, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0041c9d0, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0041ca00, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0041ca00, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0041ca30, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0041ca30, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0041ca40, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0041ca40, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0041ca70, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0041ca70, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0041ca80, nfs::containers::WordDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0041ca80, nfs::containers::WordDistanceNative);
NFS_BIND_CODE(0x0040d990, nfs::containers::PairDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0040d990, nfs::containers::PairDistanceNative);
NFS_BIND_CODE(0x0040ddf0, nfs::containers::PairDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0040ddf0, nfs::containers::PairDistanceNative);
NFS_BIND_CODE(0x0041c3a0, nfs::containers::PairDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0041c3a0, nfs::containers::PairDistanceNative);
NFS_BIND_CODE(0x0041c970, nfs::containers::PairDistanceNative);
NFS_DIAGNOSTIC_CODE(0x0041c970, nfs::containers::PairDistanceNative);
