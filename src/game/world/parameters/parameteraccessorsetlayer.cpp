#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "game/world/parameters/parameteraccessor.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void* GetAutoParameterAccessors_7585b0();
}  // namespace nfs::world



// ParameterAccessor_SetLayer, zWorld.obj.

namespace nfs::sweep19 {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using ThisOnlyFn = void NFS_THISCALL(void*);

}  // namespace

// 0x00758600. Re-parents a listener. Vtable slot 2 stops it, it leaves
// whatever list it is on, and the new owner goes to +0x0C. With an owner it
// is started again through slot 5 and linked at the tail of the owner's ring
// at +0x20; without one, and only if +0x10 is set, it goes on the global list
// 0x007585B0 answers instead.
void NFS_THISCALL ParameterAccessor_SetLayer(void* self, void* owner) {
    auto* const parameteraccessor = static_cast<::nfs::world::ParameterAccessor*>(self);
    void* const* vtable = static_cast<void* const*>(parameteraccessor->field_0);
    reinterpret_cast<ThisOnlyFn*>(vtable[2])(self);
    if (parameteraccessor->field_c != nullptr) {
        void* const next = parameteraccessor->field_4;
        void* const previous = parameteraccessor->field_8;
        At<void*>(previous, 0x0) = next;
        At<void*>(next, 0x4) = previous;
    }
    parameteraccessor->field_c = owner;
    if (owner != nullptr) {
        vtable = static_cast<void* const*>(parameteraccessor->field_0);
        reinterpret_cast<ThisOnlyFn*>(vtable[5])(self);
        unsigned char* const held =
            static_cast<unsigned char*>(parameteraccessor->field_c);
        void* const tail = At<void*>(held, 0x24);
        unsigned char* const node = static_cast<unsigned char*>(self) + 4;
        unsigned char* const head = held + 0x20;
        At<void*>(tail, 0x0) = node;
        At<void*>(head, 0x4) = node;
        At<void*>(node, 0x4) = tail;
        At<void*>(node, 0x0) = head;
        return;
    }
    if (parameteraccessor->field_10_bits != 0u) {
        unsigned char* const node = static_cast<unsigned char*>(self) + 4;
        void* const list = ::nfs::Named<void*()>(&::nfs::world::GetAutoParameterAccessors_7585b0)();
        void* const previous = At<void*>(list, 0x4);
        At<void*>(previous, 0x0) = node;
        At<void*>(list, 0x4) = node;
        At<void*>(node, 0x4) = previous;
        At<void*>(node, 0x0) = list;
    }
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x00758600, nfs::sweep19::ParameterAccessor_SetLayer);
NFS_DIAGNOSTIC_CODE(0x00758600, nfs::sweep19::ParameterAccessor_SetLayer);
