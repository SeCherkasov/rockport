#include "core/field.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
void NFS_THISCALL Ramps_66c940(void* self);
}  // namespace nfs::car



// ResolveHandleWords, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Nine consecutive stores of zero are what the original writes, and what GCC
// turns into a call to memset at -O3, where the original calls nothing, so the
// fill is spelled out as the instruction the original would have used.
inline void ZeroWords(void* destination, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(0u)
                     : "memory", "cc");
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00679580 -- answer the three words the given handle stands for, out of the
// cache at 0x0092C4E8 when they are already there and out of a freshly built
// temporary when they are not.
//
// cdecl, two stack arguments, bare `ret`, answers a byte. Three callers:
// 0x00689820, 0x006EEE00 and 0x006F2850.
//
// The cache is a circular list whose sentinel is the *value* at 0x0092C4E8; a
// node's next is at +0x00, its key at +0x2C and the three words at +0x14. The
// key is asked of the handle again on every turn of the walk, which is what
// the original does -- 0x00452430 is thiscall with no stack arguments.
//
// The miss path builds a 0x2C-byte temporary on the stack: nine words cleared,
// then the key at +0x24 and a byte at +0x28. 0x00678CE0 (thiscall, `ret 0xC`)
// fills it out of the handle and answers a byte; a zero there is the only
// failure the body reports. The byte at +0x28 is raised to one before
// 0x0066C940 (thiscall, no stack arguments) is let at the temporary, which is
// the shape of a guard being armed rather than of a result being read.
bool ResolveHandleWords_679580(void* handle, unsigned* out) {
    using ReadyFn = unsigned char(void* handle);
    using BuildFn = unsigned char NFS_THISCALL(void* temporary, void* handle,
                                               unsigned zero_a, unsigned zero_b);
    using FinishFn = void NFS_THISCALL(void* temporary);

    if (::nfs::CodeAt<ReadyFn>(0x0066c9a0u)(handle) == 0) {
        return false;
    }

    void* node = At<void*>(NFS_OBJ(vehicleOverlapRegistry, .head), 0x00);
    while (node != NFS_OBJ(vehicleOverlapRegistry, .head)) {
        const unsigned key = ::nfs::attrib::HandleGetCollectionKey(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle));
        if (At<unsigned>(node, 0x2c) == key) {
            unsigned char* const words = static_cast<unsigned char*>(node) + 0x14;
            out[0] = At<unsigned>(words, 0x00);
            out[1] = At<unsigned>(words, 0x04);
            out[2] = At<unsigned>(words, 0x08);
            return true;
        }
        node = At<void*>(node, 0x00);
    }

    unsigned temporary[11];
    ZeroWords(temporary, 9);
    temporary[9] = ::nfs::attrib::HandleGetCollectionKey(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle));
    reinterpret_cast<unsigned char*>(temporary)[0x28] = 0;

    if (::nfs::CodeAt<BuildFn>(0x00678ce0u)(temporary, handle, 0, 0) == 0) {
        return false;
    }
    reinterpret_cast<unsigned char*>(temporary)[0x28] = 1;
    ::nfs::Named<FinishFn>(&::nfs::car::Ramps_66c940)(temporary);

    out[0] = temporary[3];
    out[1] = temporary[4];
    out[2] = temporary[5];
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00679580, nfs::car::ResolveHandleWords_679580);
NFS_DIAGNOSTIC_CODE(0x00679580, nfs::car::ResolveHandleWords_679580);
