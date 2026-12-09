#include "game/car/physics/physicsobject.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/sim/attachments.h"
#include "game/stl/legacy/cominterfaceprefix.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}

namespace nfs::car {
namespace {

void* VtableSlot(void* object, unsigned byte_offset) {
    return *reinterpret_cast<void* const*>(
        *static_cast<unsigned char* const*>(object) + byte_offset);
}

using FindFn = void* NFS_THISCALL(void* map, unsigned key);
using ReleaseFn = void NFS_THISCALL(void* self, void* subject);

}  // namespace

// Whole 0x00670820 operation, counted from the complete PhysicsObject.
bool PhysicsObject::AttachSubject(void* subject) {
    ::nfs::sim::SimAttachments* const delegate = field_a8;
    if (delegate == nullptr) {
        return false;
    }

    void* const tracked = field_80;
    if (tracked != nullptr) {
        if (subject != nullptr &&
            static_cast<::nfs::stl::COMInterfacePrefix*>(tracked)->list ==
            static_cast<::nfs::stl::COMInterfacePrefix*>(subject)->list) {
            return false;
        }
    } else if (subject == nullptr) {
        return false;
    }

    // Native 0x00670858 deliberately dereferences a null subject when a
    // previous subject exists. Opaque preserves that path, not a new guard.
    void* const holder =
        static_cast<::nfs::stl::COMInterfacePrefix*>(::nfs::Opaque(subject))->list;
    void* const found = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
        holder, CodeAddress(0x00667bd0u));
    if (found != nullptr) {
        // The lookup may re-enter us: this is a fresh read of the old pair.
        void* const previous = field_80;
        if (previous != nullptr) {
            void* const interface_self = reinterpret_cast<unsigned char*>(this) + 0x2c;
            reinterpret_cast<ReleaseFn*>(VtableSlot(interface_self, 0x10))(
                interface_self, previous);
            field_80 = nullptr;
            field_84 = nullptr;
        }
        field_80 = found;
        field_84 = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
            static_cast<::nfs::stl::COMInterfacePrefix*>(found)->list,
            CodeAddress(0x006200d0u));
    }

    // Both callbacks can replace the delegate; do not reuse the guard value.
    return field_a8->Attach(subject);
}

// Base and Explosion both install this reply on their +0x2c face.
struct PhysicsObjectInterface2c;
__attribute__((naked, noipa)) unsigned NFS_THISCALL PhysicsObjectDefaultSlot29(
    const PhysicsObjectInterface2c*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

bool NFS_THISCALL PhysicsObject::AttachNative(void* self, void* subject) {
    auto* const object = reinterpret_cast<PhysicsObject*>(
        static_cast<unsigned char*>(self) - 0x2c);
    return object->AttachSubject(subject);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00670820, nfs::car::PhysicsObject::AttachNative);
NFS_DIAGNOSTIC_CODE(0x00670820, nfs::car::PhysicsObject::AttachNative);

namespace nfs::car {

bool NFS_THISCALL AttachPhysicsObjectFromInterface(void* face, void* object) {
    return PhysicsObject::AttachNative(static_cast<char*>(face) - 0x14, object);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00686be0, nfs::car::AttachPhysicsObjectFromInterface);
NFS_DIAGNOSTIC_CODE(0x00686be0, nfs::car::AttachPhysicsObjectFromInterface);

NFS_BIND_CODE(0x006869f0, nfs::car::PhysicsObjectDefaultSlot29);
NFS_DIAGNOSTIC_CODE(0x006869f0, nfs::car::PhysicsObjectDefaultSlot29);
