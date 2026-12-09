#include "core/field.h"
#include "game/sim/bound_interface_registry.h"
#include "game/math/vectors/vector_constants.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// GetVector, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x005E91A0, 80 bytes. Looks the key at +0x0 up in the keyed table (begin
// at 0x0092FEB4, count of eight-byte nodes at 0x0092FEBC; 0x005D51F0,
// cdecl begin, end, key); a node with an object at +0x4 answers through the
// object's slot +0x68 with the same out argument (tail call). Otherwise --
// no key, no node, no object -- the three words at 0x008A2FB4 go to the out
// argument. Thiscall, `ret 0x4`.
using Get5e91a0SearchFn = void* (void* begin, void* end, unsigned key);
using Get5e91a0SlotFn = void NFS_THISCALL(void* object, unsigned* out);

void NFS_THISCALL GetVector_5e91a0(void* self, unsigned* out) {
    const unsigned key = At<unsigned>(self, 0x0);
    if (key != 0u) {
        unsigned char* const begin = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const node = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            begin, begin + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, key);
        if (node != nullptr) {
            void* const object = At<void*>(node, 0x4);
            if (object != nullptr) {
                Slot<Get5e91a0SlotFn>(object, 0x68)(object, out);
                return;
            }
        }
    }
    out[0] = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    out[1] = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    out[2] = ::nfs::math::vectorConstants.ZeroVectorBits(2);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e91a0, nfs::race::GetVector_5e91a0);
NFS_DIAGNOSTIC_CODE(0x005e91a0, nfs::race::GetVector_5e91a0);
