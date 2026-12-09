#include "core/hook.h"
#include "core/opaque.h"
#include "game/sim/smackable_physics_registry.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// 0x006ED390 -- 158 bytes, cdecl (plain `ret`), two stack words. The first is
// never read: 0x00684C8C and the two other call sites push a pointer there and
// the body touches only the second, a flag whose low byte alone is looked at
// (0x006ED396 reads it as a byte). Both words are still named here, because a
// cdecl call with one word declared where two are pushed leaves the count
// wrong for anyone who reads this later.
//
// It walks the array at 0x0092CA88 and lets go of as many of its items as it
// takes to bring the count at 0x009377D0 down, then answers whether the count
// is now under the mark. The mark is 0x60 when the flag is set and 0x48 when
// it is not -- MSVC wrote that as `neg`/`sbb`/`and 0x18`/`add 0x48`, which is
// the flag turned into nought or 0x18.
//
//   0x0092CA8C  the elements
//   0x0092CA94  how many
//   0x009377D0  the count being brought down
//
// How many may go is worked out once, before the walk, as the count less 0x48,
// and the walk stops as soon as that allowance runs out. Every item is asked
// slot 1 first; if it says yes, the thing it holds at +0x4 is searched for the
// key 0x00402830 through 0x005D59F0 -- thiscall, `ret 0x4`, an answer or null.
// The key is a six-byte function that answers its own address
// (`mov eax,0x402830; ret`), which is how this code names a type. What comes
// back is asked slot 22, and only its yes leads to slot 2 and to one off the
// allowance.
//
// The end of the walk is worked out again at the bottom of every turn
// (0x006ED40B), because slot 2 may take the item out of the very array being
// walked; the pointer walking it is not reloaded, and that is left as it is.
//
// The answer is `cmp`/`sbb`/`neg` at 0x006ED422, which is an unsigned `less
// than` turned into nought or one -- and it re-reads the count rather than
// counting what the walk let go of.

namespace nfs::array {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

using AskFn = bool NFS_THISCALL(void* self);
using DropFn = void NFS_THISCALL(void* self);

// 0x005D59F0: thiscall, `ret 0x4`. The key is an address, not a number.
using FindFn = void* NFS_THISCALL(void* self, const void* key);

template <class Fn>
inline Fn* Slot(void* object, unsigned index) {
    return (*reinterpret_cast<Fn* const* const*>(object))[index];
}

}  // namespace

bool ShedUnderLimit(void*, unsigned char wanted) {
    const unsigned mark = wanted != 0 ? 0x18u + 0x48u : 0x48u;
    int allowance = static_cast<int>(Global<const unsigned>(NFS_AT(bss_009377D0)) - 0x48u);

    if (allowance >= 0) {
        const auto& bindings = sim::SmackablePhysicsBindings();
        const unsigned* walk = *Opaque(&bindings.data);
        const unsigned* end = walk + *Opaque(&bindings.count);
        if (walk != end) {
            do {
                if (allowance < 0) {
                    break;
                }

                void* const item = reinterpret_cast<void*>(*walk);
                if (Slot<AskFn>(item, 1)(item)) {
                    void* const held =
                        ::nfs::CodeAt<FindFn>(0x005d59f0u)(At<void*>(item, 4),
                        ::nfs::OpaqueAt<const void>(CodeAddress(0x00402830u)));
                    if (held != nullptr && Slot<AskFn>(held, 22)(held)) {
                        Slot<DropFn>(held, 2)(held);
                        --allowance;
                    }
                }

                ++walk;
                end = *Opaque(&bindings.data) + *Opaque(&bindings.count);
            } while (walk != end);
        }
    }

    return Global<const unsigned>(NFS_AT(bss_009377D0)) < mark;
}

}  // namespace nfs::array

NFS_BIND_CODE(0x006ed390, nfs::array::ShedUnderLimit);
NFS_DIAGNOSTIC_CODE(0x006ed390, nfs::array::ShedUnderLimit);
