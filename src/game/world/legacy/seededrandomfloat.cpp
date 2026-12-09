#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
unsigned* bSetRandomSeed(unsigned key, unsigned* out);;
using bSetRandomSeedFn = unsigned*(unsigned key, unsigned* out);;
}  // namespace nfs::world

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// SeededRandomFloat, zWorld.obj.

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

}  // namespace

// 0x00733600, 52 bytes. A seeded random integer below the bound: the seed
// is +0xE8 plus the word at 0x008F8314 plus the second argument
// (bSetRandomSeed 0x00462890, cdecl, into a state word the original keeps
// in the second argument's slot), then bRandom 0x0045D9A0 (cdecl, bound
// and state). thiscall, `ret 0x8`.
using Random733600SeedFn = unsigned* (unsigned seed, unsigned* state);

// 0x00733640, 52 bytes. The same seed with the scaled float random
// 0x0045D9E0 (cdecl, the range as a float word, st(0) answer). thiscall,
// `ret 0x8`, st(0) answer.
using Random733640Fn = long double(unsigned range, unsigned* state);

long double NFS_THISCALL SeededRandomFloat_733640(void* self, unsigned range,
                                                  unsigned salt) {
    unsigned state;
    ::nfs::Named<::nfs::world::bSetRandomSeedFn>(&::nfs::world::bSetRandomSeed)(
        At<unsigned>(self, 0xe8) + NFS_OBJ(data_008F8314) + salt,
        &state);
    return ::nfs::CodeAt<Random733640Fn>(0x0045d9e0u)(range, &state);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00733640, nfs::world::SeededRandomFloat_733640);
NFS_DIAGNOSTIC_CODE(0x00733640, nfs::world::SeededRandomFloat_733640);
