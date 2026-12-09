#include "game/expr/builtin_vectors.h"
#include "game/containers/sorted_pair_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/expr/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// The three-operand builtin call of the expression evaluator. The one- and
// two-operand calls are in expr/evaluate2.cpp (0x005D5BB0, 0x005D5BF0) and
// one more in expr/builtincall.cpp (0x005D5C70). Continues evaluate2.cpp.

namespace nfs::expr {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005D4A90, LowerBound8 (ours, stl/rangeops.cpp): cdecl, bare `ret`, reads
// four words (the answer through the first); MSVC pushes the comparator by
// value as a fifth, which the body never reads.


}  // namespace

// The function of an entry of the table at 0x0091DE18. The table setup
// 0x005D7B70 puts exactly one function there (`mov ecx,0x91de18` at
// 0x005D7F7F): 0x005CCFF0, the three-vector length (math/scalar.cpp,
// Length3Bits), cdecl, bare `ret`, reading [esp+0x4], [esp+0x8] and
// [esp+0xC]. The original pushes only the first operand; the other two
// words the callee reads are what is left of the search call beneath it:
// the pointer the answer was written through, then the begin word.
using Builtin_5d5c30Fn = unsigned(unsigned operand, void** stale_found,
                                  void* stale_begin);

// 0x005D5C30, 57 bytes. lower_bound by `name` over the table whose begin and
// end words sit at 0x0091DE1C/0x0091DE20 (the landing entry is not checked
// against the end or the name, as in the original), then the function at
// +0x4 of the entry is called with the first operand as the only word
// pushed (`push edx` at 0x005D5C61 over the uncleaned five words of the
// search, `add esp,0x20` cleaning both and the two locals). The caller
// 0x005D831C passes four words (name and three operands, `add esp,0x10`);
// the second and third operands are never read. cdecl, bare `ret`, the
// callee's eax handed back as is.
unsigned CallThree_5d5c30(unsigned name, unsigned first) {
    void* entry;
    const auto& table = BuiltinVectors::ForArity(3);
    void* const begin = table.begin;
    ::nfs::containers::SortedPairLookup::LowerBoundTo(
        &entry, begin, table.end, &name);
    return At<Builtin_5d5c30Fn*>(entry, 0x4u)(first, &entry, begin);
}

}  // namespace nfs::expr

NFS_BIND_CODE(0x005d5c30, nfs::expr::CallThree_5d5c30);
NFS_DIAGNOSTIC_CODE(0x005d5c30, nfs::expr::CallThree_5d5c30);
