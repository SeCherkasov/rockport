#include "game/expr/builtin_vectors.h"
#include "game/containers/sorted_pair_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/expr/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// One more of the builtin calls of the expression evaluator; the other two
// written so far are in expr/evaluate2.cpp (0x005D5BB0, 0x005D5BF0). Belongs
// next to them.

namespace nfs::expr {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005D4A90, LowerBound8 (ours, stl/rangeops.cpp): the answer through the
// first word, the comparator by value last.


}  // namespace

// The function of an entry: cdecl, one word; its eax is handed back as is.
using Builtin_5d5c70Fn = unsigned(unsigned operand);

// 0x005D5C70, 57 bytes. The same shape as 0x005D5BB0 over the table whose
// begin and end words sit at 0x0091DE2C/0x0091DE30: lower_bound by `name`
// (the landing entry is not checked against the end or the name, as in the
// original), then the function at +0x4 of the entry with the one operand
// word. cdecl, two stack words, bare `ret`.
unsigned CallBuiltin_5d5c70(unsigned name, unsigned operand) {
    const auto& table = BuiltinVectors::ForArity(4);
    void* entry;
    ::nfs::containers::SortedPairLookup::LowerBoundTo(
        &entry, table.begin, table.end, &name);
    return At<Builtin_5d5c70Fn*>(entry, 0x4u)(operand);
}

}  // namespace nfs::expr

NFS_BIND_CODE(0x005d5c70, nfs::expr::CallBuiltin_5d5c70);
NFS_DIAGNOSTIC_CODE(0x005d5c70, nfs::expr::CallBuiltin_5d5c70);
