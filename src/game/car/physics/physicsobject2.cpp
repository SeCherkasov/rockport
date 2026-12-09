#include "core/hook.h"
#include "core/original.h"
#include "game/car/physics/physicsobject.h"

// PVehicle members (table 0x008AA940) that go through the rigid body the
// physics object keeps at +0x4C. Next to car/physicsobject.cpp.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00670620, 15 bytes. Slot 12 of 0x008AA940 (and 0x00669770 in the two
// sibling tables): asks the object for its rigid body through its own slot
// 0x54 (0x00686AB0, `mov eax,[ecx+0x4C]; ret`) and tail-jumps to slot 0xA8
// of that body with the caller's word in place. Slot 0xA8 of the rigid body
// tables 0x008A9770, 0x008ACA48 and 0x008ACC80 is in all three an adjustor
// (`sub ecx,0x48`) onto a `ret 4` body, so the word is one. thiscall, one
// stack word, `ret 4` (the callee's).
using Body670620Fn = void* NFS_THISCALL(void* self);
using Forward670620Fn = void* NFS_THISCALL(void* body, unsigned word);

void* NFS_THISCALL ForwardToBody_670620(void* self, unsigned word) {
    void* const body = Slot<Body670620Fn>(self, 0x54)(self);
    return Slot<Forward670620Fn>(body, 0xa8)(body, word);
}

template <unsigned FaceOffset>
const float* NFS_THISCALL PhysicsObject::PositionFromFace(const void*) {
    // Give the provider the original return address and no new stack frame.
    constexpr int body = static_cast<int>(offsetof(PhysicsObject, field_78)) -
                         static_cast<int>(FaceOffset);
    asm volatile("movl %c[body](%%ecx),%%eax\n\ttestl %%eax,%%eax\n\tje 1f\n\t"
                 "movl %%eax,%%ecx\n\tmovl (%%ecx),%%eax\n\tjmp *0x20(%%eax)\n\t"
                 "1: movl $" NFS_ASM_AT(nfs_math_vector_constants, +0x00, 0x008a2fb4) ",%%eax\n\tret"
                 :: [body] "i"(body) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00670620, nfs::car::ForwardToBody_670620);
NFS_DIAGNOSTIC_CODE(0x00670620, nfs::car::ForwardToBody_670620);
NFS_BIND_CODE(0x00686ad0, nfs::car::PhysicsObject::PositionFromFace<0x2c>);
NFS_DIAGNOSTIC_CODE(0x00686ad0, nfs::car::PhysicsObject::PositionFromFace<0x2c>);
NFS_BIND_CODE(0x006874e0, nfs::car::PhysicsObject::PositionFromFace<0xac>);
NFS_DIAGNOSTIC_CODE(0x006874e0, nfs::car::PhysicsObject::PositionFromFace<0xac>);
NFS_BIND_CODE(0x00688010, nfs::car::PhysicsObject::PositionFromFace<0x2c>);
NFS_DIAGNOSTIC_CODE(0x00688010, nfs::car::PhysicsObject::PositionFromFace<0x2c>);

namespace nfs::car {

// The body provider keeps the original return address through both interfaces.
__attribute__((naked, noipa)) const float* NFS_THISCALL GetVehicleBodyPositionFromInterface(const void*) {
    asm volatile("subl $0x80, %%ecx\n\tjmp %P0"
        : : "i"(&PhysicsObject::PositionFromFace<0x2cu>) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00688340, nfs::car::GetVehicleBodyPositionFromInterface);
NFS_DIAGNOSTIC_CODE(0x00688340, nfs::car::GetVehicleBodyPositionFromInterface);
