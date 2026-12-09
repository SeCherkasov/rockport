#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/physics/physicsobject.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// IsOwnedBy, zPhysics.obj.

namespace nfs::car {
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

namespace {

// 0x005D51F0 UTL::Collections::_KeyedNode::Search -- cdecl, three words:
// the 8-byte node for a key in [first, last), or null.
using Search676fd0Fn = const void*(const void* first, const void* last,
                                   unsigned key);
using Owner676fd0Fn = unsigned NFS_THISCALL(void* self);

// The object registered for a handle in the keyed list at 0x92FEB4
// (count at 0x92FEBC), or null. The callers test the handle themselves.
inline void* Resolve676fd0(unsigned handle) {
    const unsigned char* const first =
        Global<const unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
    const void* const node = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first, first + Global<int>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8, handle);
    if (node == nullptr) {
        return nullptr;
    }
    return static_cast<void* const*>(node)[1];
}

}  // namespace

// 0x00677070, 132 bytes. PhysicsObject::IsOwnedBy: walk the owner chain
// from the handle at +0x34 and answer true at the object whose own handle
// (+0x8) is the other's; false for a null other, a missing link or a
// chain that loops onto itself. thiscall, `ret 0x4`.
bool NFS_THISCALL IsOwnedBy_677070(void* self, void* other) {
    // self is the subobject at +0x2C: this body is slot 15 of table
    // 0x008AA518, which the constructor 0x00686790 lays at +0x2C.
    auto* const physicsObject = reinterpret_cast<::nfs::car::PhysicsObject*>(
        static_cast<unsigned char*>(self) - 0x2c);
    if (other == nullptr) {
        return false;
    }
    const unsigned wanted = At<unsigned>(other, 0x8);
    const unsigned handle = physicsObject->field_60;
    if (handle == 0u) {
        return false;
    }
    const unsigned char* const first =
        Global<const unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
    const void* const node = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first, first + Global<int>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8, handle);
    if (node == nullptr) {
        return false;
    }
    void* object = static_cast<void* const*>(node)[1];
    if (object == nullptr) {
        return false;
    }
    for (;;) {
        if (At<unsigned>(object, 0x8) == wanted) {
            return true;
        }
        const unsigned owner = Slot<Owner676fd0Fn>(object, 0x34)(object);
        void* const next = owner != 0u ? Resolve676fd0(owner) : nullptr;
        if (object == next) {
            return false;
        }
        object = next;
        if (next == nullptr) {
            return false;
        }
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00677070, nfs::car::IsOwnedBy_677070);
NFS_DIAGNOSTIC_CODE(0x00677070, nfs::car::IsOwnedBy_677070);
