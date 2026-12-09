#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/preserve.h"

// 0x006040F0 -- is one of these two records the other's parent?
//
// Both records carry a CollectionHandle at four and a byte of flags at twenty;
// bit zero of that byte is what says the record's collection is allowed to
// have a parent at all, and a record without it is never asked for one.
//
// The question is asked in both directions, in this order: first whether the
// first record's parent is the second's collection, and only if that fails
// whether the second's parent is the first's collection. Identity answers yes
// before either lookup, and a null on one side alone answers no.
//
// The arguments arrive in registers and not on the stack: 0x0061BED0 and
// 0x0061C140, its only two call sites, both write `mov eax,...; mov esi,...`
// straight in front of the `call`, and the body opens on `mov edi,eax` with
// esi never written. No C++ declaration can say that, so the thunk from
// preserve.h puts the two registers where the body's first two parameters are
// -- esi first, because it is pushed last.
//
// The answer is in al and there are no stack arguments, so the drop is the
// thunk's own two words and the `ret` is bare.

namespace nfs::attrib {
namespace {

template <class T>
inline T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(base) + offset);
}

inline CollectionHandle* HandleOf(void* record) {
    return reinterpret_cast<CollectionHandle*>(
        static_cast<unsigned char*>(record) + 4);
}

// Bit zero of the flags byte at twenty, tested at 0x00604107 and 0x00604125.
inline constexpr unsigned char kHasParent = 0x01;

bool IsParentOfBody(void* second, void* first) {
    if (first == second) {
        return true;
    }
    if (first == nullptr || second == nullptr) {
        return false;
    }

    if ((At<unsigned char>(first, 0x14) & kHasParent) != 0 &&
        HandleOf(first)->ParentKey() ==
            HandleOf(second)->Key()) {
        return true;
    }

    if ((At<unsigned char>(second, 0x14) & kHasParent) == 0) {
        return false;
    }

    return HandleOf(second)->ParentKey() ==
           HandleOf(first)->Key();
}

}  // namespace

NFS_TAKE_ESI_EAX_CDECL_R(0, bool, IsParentOf_6040f0,
                         ([[maybe_unused]] void* second,
                          [[maybe_unused]] void* first),
                         IsParentOfBody)

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006040f0, nfs::attrib::IsParentOf_6040f0);
NFS_DIAGNOSTIC_CODE(0x006040f0, nfs::attrib::IsParentOf_6040f0);
