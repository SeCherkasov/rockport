#include "game/containers/pair_sequence.h"
#include "game/containers/sorted_pair_lookup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/stl/algorithms/sortedmap.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// The sorted flat vector of eight-byte pairs, seen from above: the three
// operations the constructors in msvc/construct*.cpp lean on. The layout is
// the one rangeops.cpp already established -- begin at +0x4, end at +0x8,
// pairs of {key, value} kept ordered by key. The pair-search profiles use
// SortedPairLookup; the separate traffic profile retains its existing seam.

namespace nfs::stl {

struct Pair {
    unsigned key;
    unsigned value;
};


namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace



// Compatible actual-cell entry is implemented by InterfaceRegistry.
void* NFS_THISCALL SortedFindValue8(void*, unsigned);

// Compatible actual-cell entry is implemented by InterfaceRegistry.
void* NFS_THISCALL SortedRemoveValue8(void*, const void*);

// Compatible actual-cell entry is implemented by InterfaceRegistry.
void* NFS_THISCALL SortedInsert8(void*, unsigned, const void*);

// 0x004CF6B0: THIS/two raw words, RET8. UpperBound receives five cdecl
// words and publishes its iterator into the true incoming key slot E+4.
// Keep the original pair-word stores, formal reload and InsertPooledBoundary call;
// relay the child's full EAX without assuming its return is non-null.
// This native frame preserves the observable formal/self-field overlap.
void* NFS_THISCALL SortedInsert8_4cf6b0([[maybe_unused]] void* self,
                                        [[maybe_unused]] unsigned key,
                                        [[maybe_unused]] const void* value) {
    asm volatile(
        ".byte 0x83,0xec,0x08\n\t"  // 0x4cf6b0: sub      esp,0x8
        ".byte 0x8b,0x44,0x24,0x0c\n\t"  // 0x4cf6b3: mov      eax,DWORD PTR [esp+0xc]
        ".byte 0x56\n\t"  // 0x4cf6b7: push     esi
        ".byte 0x8b,0xf1\n\t"  // 0x4cf6b8: mov      esi,ecx
        ".byte 0x8b,0x4c,0x24,0x14\n\t"  // 0x4cf6ba: mov      ecx,DWORD PTR [esp+0x14]
        ".byte 0x6a,0x00\n\t"  // 0x4cf6be: push     0x0
        ".byte 0x89,0x44,0x24,0x08\n\t"  // 0x4cf6c0: mov      DWORD PTR [esp+0x8],eax
        ".byte 0x8b,0x46,0x08\n\t"  // 0x4cf6c4: mov      eax,DWORD PTR [esi+0x8]
        ".byte 0x8d,0x54,0x24,0x08\n\t"  // 0x4cf6c7: lea      edx,[esp+0x8]
        ".byte 0x52\n\t"  // 0x4cf6cb: push     edx
        ".byte 0x50\n\t"  // 0x4cf6cc: push     eax
        ".byte 0x89,0x4c,0x24,0x14\n\t"  // 0x4cf6cd: mov      DWORD PTR [esp+0x14],ecx
        ".byte 0x8b,0x4e,0x04\n\t"  // 0x4cf6d1: mov      ecx,DWORD PTR [esi+0x4]
        ".byte 0x51\n\t"  // 0x4cf6d4: push     ecx
        ".byte 0x8d,0x44,0x24,0x20\n\t"  // 0x4cf6d5: lea      eax,[esp+0x20]
        ".byte 0x50\n\t"  // 0x4cf6d9: push     eax
        ".byte 0xe8\n\t"  // 0x4cf6da: call     0x4c9940
        ".long %c[upperBound] - . - 4\n\t"
        ".byte 0x8b,0x54,0x24,0x24\n\t"  // 0x4cf6df: mov      edx,DWORD PTR [esp+0x24]
        ".byte 0x83,0xc4,0x14\n\t"  // 0x4cf6e3: add      esp,0x14
        ".byte 0x8d,0x4c,0x24,0x04\n\t"  // 0x4cf6e6: lea      ecx,[esp+0x4]
        ".byte 0x51\n\t"  // 0x4cf6ea: push     ecx
        ".byte 0x6a,0x01\n\t"  // 0x4cf6eb: push     0x1
        ".byte 0x52\n\t"  // 0x4cf6ed: push     edx
        ".byte 0x8b,0xce\n\t"  // 0x4cf6ee: mov      ecx,esi
        ".byte 0xe8\n\t"  // 0x4cf6f0: call     0x4cd920
        ".long %c[insert] - . - 4\n\t"
        ".byte 0x5e\n\t"  // 0x4cf6f5: pop      esi
        ".byte 0x83,0xc4,0x08\n\t"  // 0x4cf6f6: add      esp,0x8
        ".byte 0xc2,0x08,0x00\n\t"  // 0x4cf6f9: ret      0x8
        : : [upperBound] "i"(&::nfs::containers::SortedPairLookup::UpperBoundTo),
            [insert] "i"(&::nfs::containers::PairSequence::InsertPooledBoundary)
        : "eax", "ecx", "edx", "cc", "memory",
              "st", "st(1)", "st(2)", "st(3)",
              "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x0040E200 and nine copies: the map at a fixed field of the object, asked for
// one key and the answer left in the out-word. The answer of the shape itself
// is whether anything was found. A missing map is not an error: the out-word
// goes to null and the answer is false.
//
// The map is the word at +0x04 of what the field holds, and the key is a code
// address -- these maps are keyed by the address of a class's own function,
// which is how the game spells a type identity here.
template <unsigned Field, unsigned Key>
unsigned char NFS_THISCALL FetchByKey(void* self, void** out) {
    void* const holder = *reinterpret_cast<void**>(
        static_cast<unsigned char*>(self) + Field);
    if (holder == nullptr) {
        *out = nullptr;
        return 0u;
    }
    // The native find returns through asm; retain the result publication.
    using FindFn = decltype(SortedFindValue8);
    void* const found = ::nfs::Opaque(::nfs::Named<FindFn>(&SortedFindValue8))(
        *reinterpret_cast<void**>(static_cast<unsigned char*>(holder) + 0x4),
        CodeAddress(Key));
    *out = found;
    return found != nullptr ? 1u : 0u;
}

// 0x004306D0 and three more: 0x004CCA50, 0x00509540 and 0x00680AF0. The find
// above once again, and two things separate them from it. The pair the search
// is handed is a whole {key, 0} built on the stack rather than the key alone,
// and the container is not always at the head of the object: 0x00509540 keeps
// it at +0x398. The answer goes back as a number rather than a pointer --
// these callers store handles in the value word, not addresses.
//
// The original points the returned iterator at its own argument slot and pops
// it on the way out, so nothing of it survives the return; a local does the
// same job here. Three of the four lower_bounds are ours and go by name;
// 0x0042D900 is still the game's and goes by address. The fifth, null argument
// the original pushes is dropped for the reason SortedFindValue8 gives: the
// caller cleans the stack on both sides.
namespace {

using BoundFn = Pair**(Pair**, Pair*, Pair*, const unsigned*);

template <class Bound>
unsigned SortedFindAt(void* self, unsigned key, unsigned base, Bound bound) {
    Pair probe;
    probe.key = key;
    probe.value = 0u;

    Pair* const last = At<Pair*>(self, base + 0x8u);
    Pair* found = nullptr;
    bound(&found, At<Pair*>(self, base + 0x4u), last, &probe.key);
    if (found == last || found->key != key) {
        return 0u;
    }
    return found->value;
}

}  // namespace

// A function pointer written as a literal address must reach the inlined
// helper through `Opaque`. At -O2 and above GCC constant-propagates the
// address into the helper and then tries to resolve it to a symbol; there is
// none at a game address, so it declares the call unreachable and emits the
// whole function as a single `ud2`. Nothing warns, and in the game it is
// SIGILL on the first call. See docs/WORKFLOW.md.
// 0x004306D0
unsigned NFS_THISCALL AITrafficManager_PatternMap_Find(void* self, unsigned key) {
    return SortedFindAt(self, key, 0x0u,
                        ::nfs::Opaque(::nfs::CodeAt<BoundFn>(0x0042d900u)));
}
// 0x004CCA50, and 0x00680AF0 is the same instantiation byte for byte: the
// container is at the head of the object and uses the shared pair lookup.
unsigned NFS_THISCALL SortedFindKey_4cca50(void* self, unsigned key) {
    return SortedFindAt(self, key, 0x0u,
                        &::nfs::containers::SortedPairLookup::LowerBoundTo);
}


// 0x00509540
unsigned NFS_THISCALL EmitterSystem_FindLibrary(void* self, unsigned key) {
    return SortedFindAt(
        self, key, 0x398u,
        &::nfs::containers::SortedPairLookup::LowerBoundTo);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x005d59f0, nfs::stl::SortedFindValue8);
NFS_DIAGNOSTIC_CODE(0x005d59f0, nfs::stl::SortedFindValue8);
NFS_BIND_CODE(0x005d5a50, nfs::stl::SortedRemoveValue8);
NFS_DIAGNOSTIC_CODE(0x005d5a50, nfs::stl::SortedRemoveValue8);
NFS_BIND_CODE(0x005d7930, nfs::stl::SortedInsert8);
NFS_DIAGNOSTIC_CODE(0x005d7930, nfs::stl::SortedInsert8);
NFS_BIND_CODE(0x004cf6b0, nfs::stl::SortedInsert8_4cf6b0);
NFS_DIAGNOSTIC_CODE(0x004cf6b0, nfs::stl::SortedInsert8_4cf6b0);

NFS_BIND_CODE(0x0040e200, nfs::stl::FetchByKey<0x1cu, 0x004037e0u>);
NFS_DIAGNOSTIC_CODE(0x0040e200, nfs::stl::FetchByKey<0x1cu, 0x004037e0u>);
NFS_BIND_CODE(0x0040e240, nfs::stl::FetchByKey<0x1cu, 0x00403700u>);
NFS_DIAGNOSTIC_CODE(0x0040e240, nfs::stl::FetchByKey<0x1cu, 0x00403700u>);
NFS_BIND_CODE(0x0040e2a0, nfs::stl::FetchByKey<0x1cu, 0x004040e0u>);
NFS_DIAGNOSTIC_CODE(0x0040e2a0, nfs::stl::FetchByKey<0x1cu, 0x004040e0u>);
NFS_BIND_CODE(0x0040e300, nfs::stl::FetchByKey<0x1cu, 0x00402820u>);
NFS_DIAGNOSTIC_CODE(0x0040e300, nfs::stl::FetchByKey<0x1cu, 0x00402820u>);
NFS_BIND_CODE(0x0040e460, nfs::stl::FetchByKey<0x1cu, 0x00403f90u>);
NFS_DIAGNOSTIC_CODE(0x0040e460, nfs::stl::FetchByKey<0x1cu, 0x00403f90u>);
NFS_BIND_CODE(0x0040e640, nfs::stl::FetchByKey<0x14u, 0x004040e0u>);
NFS_DIAGNOSTIC_CODE(0x0040e640, nfs::stl::FetchByKey<0x14u, 0x004040e0u>);
NFS_BIND_CODE(0x0040e6c0, nfs::stl::FetchByKey<0x1cu, 0x004039e0u>);
NFS_DIAGNOSTIC_CODE(0x0040e6c0, nfs::stl::FetchByKey<0x1cu, 0x004039e0u>);
NFS_BIND_CODE(0x0040e680, nfs::stl::FetchByKey<0x14u, 0x004039f0u>);
NFS_DIAGNOSTIC_CODE(0x0040e680, nfs::stl::FetchByKey<0x14u, 0x004039f0u>);
NFS_BIND_CODE(0x0041ce30, nfs::stl::FetchByKey<0x1cu, 0x004039f0u>);
NFS_DIAGNOSTIC_CODE(0x0041ce30, nfs::stl::FetchByKey<0x1cu, 0x004039f0u>);
NFS_BIND_CODE(0x0041ce70, nfs::stl::FetchByKey<0x14u, 0x004039d0u>);
NFS_DIAGNOSTIC_CODE(0x0041ce70, nfs::stl::FetchByKey<0x14u, 0x004039d0u>);

NFS_BIND_CODE(0x004306d0, nfs::stl::AITrafficManager_PatternMap_Find);
NFS_DIAGNOSTIC_CODE(0x004306d0, nfs::stl::AITrafficManager_PatternMap_Find);
NFS_BIND_CODE(0x004cca50, nfs::stl::SortedFindKey_4cca50);
NFS_DIAGNOSTIC_CODE(0x004cca50, nfs::stl::SortedFindKey_4cca50);
NFS_BIND_CODE(0x00680af0, nfs::stl::SortedFindKey_4cca50);
NFS_DIAGNOSTIC_CODE(0x00680af0, nfs::stl::SortedFindKey_4cca50);
NFS_BIND_CODE(0x00509540, nfs::stl::EmitterSystem_FindLibrary);
NFS_DIAGNOSTIC_CODE(0x00509540, nfs::stl::EmitterSystem_FindLibrary);
