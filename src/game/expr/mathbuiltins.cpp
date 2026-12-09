#include "game/expr/builtin_vectors.h"
#include "game/array/element_lifetime.h"
#include "game/runtime/exit_registry.h"
#include "game/containers/partition_sort.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/expr/original_data/objects.h"

// The built-in functions of the expression evaluator.
//
// "Expression evaluator" is our name for the subsystem, not one found in the
// image — there is no string for it. What the surrounding code does is not in
// doubt, though. Five vectors of {hash, function} pairs stand side by side at
// 0x0091DDE8, one per argument count; five dispatchers (0x005D5BB0, 0x005D5BF0,
// 0x005D5C30, 0x005D5C70 and their neighbour) each take the vector of their own
// arity, run a lower_bound over it by hash — 0x005D4A90 compares the dword at
// offset 0 of an 8-byte element — and call through the pointer at offset 4.
// That is a name-to-function table for a language with functions of nought to
// four arguments, and the twenty-two names it is seeded with here are the C
// math library.
//
// The names themselves are not in the table: only the hash of each survives.
// They are still readable because the original hashes them at RUNTIME, from
// string constants that are still in .rdata, and pushes the length as a
// literal beside each one. Every one of the twenty-two lengths agrees with the
// string it is pushed with, which is what fixes the pairing.
//
// The guard at 0x0091DD98 matters. The caller can reach this more than once,
// and without the guard every arrival would append twenty-two more entries; the
// lower_bound would then still find something, but not necessarily the first of
// the duplicates, and nothing would look wrong until a formula picked the wrong
// copy.

namespace nfs::stl {
// 0x005D7830, restored in stl/vectorpushwide.cpp: push_back on a vector of
// eight-byte entries. The parameters are spelled `void*` there and repeated
// that way here -- the vector's own type has internal linkage.
void NFS_THISCALL PushBackEntry_5d7830(void* self, const void* value);
}  // namespace nfs::stl

namespace nfs::expr {
constinit BuiltinVector BuiltinVectors::vectors_[BuiltinVectors::Count]{};
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The guard. One byte, set on the way out.
unsigned char* const kSeeded = reinterpret_cast<unsigned char*>(NFS_AT_INT(bss_0091DD98));

struct Entry {
    unsigned hash;  // +0x00  the key lower_bound compares
    void*    fn;    // +0x04
};
static_assert(sizeof(Entry) == 8, "");

// 0x005D7830, restored in stl/vectorpushwide.cpp and called by name: the
// address carries our own jump now and would come straight back. It is
// thiscall and ends `ret 0x4` -- it takes its own argument off the stack, and
// declaring it cdecl would leave four bytes behind on each of the twenty-two
// calls.
void PushBack(BuiltinVector* self, const Entry* entry) {
    ::nfs::stl::PushBackEntry_5d7830(self, entry);
}

// Introsort over the 8-byte built-in entries. The third argument is the element count,
// used as the recursion budget — not a depth already spent.
void Sort(void* first, void* last, int count) {
    ::nfs::containers::PartitionSort::SortBuiltins(first, last, count);
}

struct Builtin {
    const char* name;
    unsigned    length;  // pushed as a literal beside the name
    unsigned    arity;
    unsigned    fn;
};

const Builtin kBuiltins[] = {
    { "sin", 3, 1, CodeAddress(0x005ccd60) },
    { "cos", 3, 1, CodeAddress(0x005ccd70) },
    { "tan", 3, 1, CodeAddress(0x005ccd80) },
    { Text(NFS_AT(rdata_008A35DC)), 4, 1, CodeAddress(0x005ccda0) },  // "asin"
    { Text(NFS_AT(rdata_008A35D4)), 4, 1, CodeAddress(0x005ccdc0) },  // "acos"
    { Text(NFS_AT(rdata_008A35CC)), 4, 1, CodeAddress(0x005ccde0) },  // "atan"
    { Text(NFS_AT(rdata_008A35C4)), 5, 2, CodeAddress(0x005cce00) },  // "atan2"
    { Text(NFS_AT(rdata_008A35BC)), 4, 1, CodeAddress(0x005cce20) },  // "sinh"
    { Text(NFS_AT(rdata_008A35B4)), 4, 1, CodeAddress(0x005cce40) },  // "cosh"
    { Text(NFS_AT(rdata_008A35AC)), 4, 1, CodeAddress(0x005cce60) },  // "tanh"
    { "exp", 3, 1, CodeAddress(0x005cce80) },
    { "log", 3, 1, CodeAddress(0x005cceb0) },
    { Text(NFS_AT(rdata_008A359C)), 5, 1, CodeAddress(0x005cced0) },  // "log10"
    { "mod", 3, 2, CodeAddress(0x005ccef0) },
    { "pow", 3, 2, CodeAddress(0x005ccf10) },
    { Text(NFS_AT(rdata_008A358C)), 4, 1, CodeAddress(0x005ccf30) },  // "sqrt"
    { Text(NFS_AT(rdata_008A3584)), 4, 1, CodeAddress(0x005ccf40) },  // "ceil"
    { "abs", 3, 1, CodeAddress(0x005ccf60) },
    { Text(NFS_AT(rdata_008A3578)), 5, 1, CodeAddress(0x005ccf70) },  // "floor"
    { Text(NFS_AT(rdata_008A3570)), 5, 1, CodeAddress(0x005ccf90) },  // "round"
    { Text(NFS_AT(rdata_008A3568)), 5, 2, CodeAddress(0x005ccfd0) },  // "hypot"
    { Text(NFS_AT(rdata_008A3560)), 7, 3, CodeAddress(0x005ccff0) },};  // "hypot3d"

}  // namespace

void RegisterMathBuiltins() {
    if (*kSeeded != 0) {
        return;
    }

    for (const Builtin& builtin : kBuiltins) {
        const Entry entry = {
            HashBufferSwapped(builtin.name, kHashSeed, 0, builtin.length),
            reinterpret_cast<void*>(builtin.fn),
        };
        PushBack(&BuiltinVectors::ForArity(builtin.arity), &entry);
    }

    // All five, including the two that were never seeded. Sorting an empty
    // range costs nothing, and shortening the loop would diverge from the
    // original for anyone who filled those two earlier.
    for (unsigned i = 0; i < BuiltinVectors::Count; ++i) {
        auto* const first = static_cast<Entry*>(BuiltinVectors::ForArity(i).begin);
        auto* const last = static_cast<Entry*>(BuiltinVectors::ForArity(i).end);
        Sort(first, last, static_cast<int>(last - first));
    }

    *kSeeded = 1;
}

}  // namespace nfs::expr

NFS_BIND_CODE(0x005d7b70, nfs::expr::RegisterMathBuiltins);
NFS_DIAGNOSTIC_CODE(0x005d7b70, nfs::expr::RegisterMathBuiltins);

namespace nfs::expr {

// Preserve the receiver result of the separate native entry at 0x005D7700.
void* NFS_THISCALL ConstructBuiltinVector(void* storage) {
    auto* const vector = static_cast<BuiltinVector*>(storage);
    vector->begin = nullptr;
    vector->end = nullptr;
    vector->capacity = nullptr;
    return storage;
}

namespace {
void NFS_THISCALL InitializeBuiltinVector(void* storage) {
    ConstructBuiltinVector(storage);
}

void DestroyBuiltinVectors() {
    ::nfs::array::DestroyElements(
        BuiltinVectors::Data(), sizeof(BuiltinVector), BuiltinVectors::Count,
        ::nfs::stl::ReleaseFastEightByteVectorStorage);
}
}  // namespace

// Native startup slot 0x008867E0 constructs the array before registering cleanup.
int InitializeBuiltinVectors() {
    ::nfs::array::ConstructElements(
        BuiltinVectors::Data(), sizeof(BuiltinVector), BuiltinVectors::Count,
        InitializeBuiltinVector, ::nfs::stl::ReleaseFastEightByteVectorStorage);
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(DestroyBuiltinVectors);
}

}  // namespace nfs::expr

NFS_BIND_CODE(0x008867e0, nfs::expr::InitializeBuiltinVectors);
NFS_DIAGNOSTIC_CODE(0x008867e0, nfs::expr::InitializeBuiltinVectors);
NFS_BIND_CODE(0x005d7700, nfs::expr::ConstructBuiltinVector);
NFS_DIAGNOSTIC_CODE(0x005d7700, nfs::expr::ConstructBuiltinVector);
