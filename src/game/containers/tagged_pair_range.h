#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::containers {
struct __attribute__((may_alias)) TaggedPair {
    volatile unsigned value;
    volatile unsigned tag;
};
static_assert(sizeof(TaggedPair) == 8 && offsetof(TaggedPair, tag) == 4);

// Non-owning view of a half-open sequence keyed by the second record word.
// The raw entries preserve borrowed incoming cells and native packet lifetime.
class TaggedPairRange final {
public:
    static unsigned CopyExceptTag(unsigned output, unsigned first, unsigned last,
                                   unsigned destination, unsigned tag);
    static unsigned RemoveTag(unsigned output, unsigned first, unsigned last,
                               unsigned tag);
    static unsigned NFS_THISCALL FindByTag(const void* storage, unsigned tag);
private:
    TaggedPairRange(unsigned first, unsigned last) : first_(first), last_(last) {}
    unsigned Locate(unsigned tag) const;
    unsigned CopyInto(unsigned destination, unsigned tag) const;
    static unsigned Compact(unsigned first, unsigned last, unsigned destination,
                             unsigned tag);
    static unsigned LocateFirst(unsigned first, unsigned last, unsigned tag);
    static unsigned FindValue(unsigned first, unsigned last, unsigned tag);
    unsigned first_, last_;
};
}  // namespace nfs::containers
