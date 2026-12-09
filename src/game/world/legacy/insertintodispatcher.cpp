#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep02 {
}  // namespace nfs::sweep02



// InsertIntoDispatcher, zSim.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x006F6AE0 and 0x006F6B40, upper_bound over sixteen- and four-byte
// records by their first word: cdecl, the answer through the first
// argument, the fifth a tag nobody reads.
using UpperBoundFn = void(unsigned char** out, unsigned char* first,
                          unsigned char* last, const void* wanted,
                          unsigned tag);

// 0x006FA4D0 and 0x006FA240, vector::insert(where, count, value) over
// sixteen- and four-byte elements: thiscall, `ret 0xc`.
using InsertNFn = void NFS_THISCALL(void* self, unsigned char* where,
                                    unsigned count, const void* value);

}  // namespace

// ---------------------------------------------------------------------------
// 0x006FBED0, 66 bytes. cdecl, bare `ret`: 0x006FBE20 written out over the
// dispatcher at 0x00988ECC -- `owner` goes into its sorted vector of words.
void InsertIntoDispatcher_6fbed0(unsigned owner) {
    void* const dispatcher = NFS_OBJ(bss_00988ECC);
    unsigned char* where = nullptr;
    ::nfs::CodeAt<UpperBoundFn>(0x006f6b40u)(
        &where, At<unsigned char*>(dispatcher, 0x4),
        At<unsigned char*>(dispatcher, 0x8), &owner, 0u);
    ::nfs::CodeAt<InsertNFn>(0x006fa240u)(dispatcher, where, 1u, &owner);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006fbed0, nfs::world::InsertIntoDispatcher_6fbed0);
NFS_DIAGNOSTIC_CODE(0x006fbed0, nfs::world::InsertIntoDispatcher_6fbed0);
