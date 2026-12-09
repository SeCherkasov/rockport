#include "game/expr/builtin_vectors.h"
#include "game/containers/sorted_pair_lookup.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/expr/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// The builtin calls of the expression evaluator (Evaluate_5d7fe0,
// expr/evaluate.cpp): each looks the name up in its own sorted table of
// eight-byte entries {name, function} and calls the function it lands on.

namespace nfs::expr {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005D4A90, LowerBound8 (ours, stl/rangeops.cpp): lower_bound over
// eight-byte entries by the word at +0x0; the answer is written through
// the first argument, the last is the comparator MSVC passes by value.


// The landing entry is used directly, as in the original.
void* FindBuiltin(const BuiltinVector& table, unsigned name) {
    void* found;
    ::nfs::containers::SortedPairLookup::LowerBoundTo(
        &found, table.begin, table.end, &name);
    return found;
}

}  // namespace

// 0x005D5BB0, 57 bytes. The one-operand builtin: the function of the
// entry found for `name` in the table at 0x0091DDFC is called with the
// operand (cdecl, one word) and its answer comes back. cdecl, two stack
// words, `ret`.
using One5d5bb0Fn = unsigned(unsigned operand);

unsigned CallOne_5d5bb0(unsigned name, unsigned operand) {
    void* const entry = FindBuiltin(BuiltinVectors::ForArity(1), name);
    return At<One5d5bb0Fn*>(entry, 0x4)(operand);
}

// 0x005D5BF0, 62 bytes. The two-operand builtin: the same over the table
// at 0x0091DE0C, the function called with both operands (cdecl, two
// words). cdecl, three stack words, `ret`.
using Two5d5bf0Fn = unsigned(unsigned first, unsigned second);

unsigned CallTwo_5d5bf0(unsigned name, unsigned first, unsigned second) {
    void* const entry = FindBuiltin(BuiltinVectors::ForArity(2), name);
    return At<Two5d5bf0Fn*>(entry, 0x4)(first, second);
}

}  // namespace nfs::expr

NFS_BIND_CODE(0x005d5bb0, nfs::expr::CallOne_5d5bb0);
NFS_DIAGNOSTIC_CODE(0x005d5bb0, nfs::expr::CallOne_5d5bb0);
NFS_BIND_CODE(0x005d5bf0, nfs::expr::CallTwo_5d5bf0);
NFS_DIAGNOSTIC_CODE(0x005d5bf0, nfs::expr::CallTwo_5d5bf0);
