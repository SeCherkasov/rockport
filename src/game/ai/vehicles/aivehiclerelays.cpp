#include "core/hook.h"
#include "core/original.h"

// Unreferenced relays of zAI.obj into the table of a held member: four
// through the body at +0xD0 of the AI vehicle (the member Field_405370 in
// ai/aivehiclequeries.cpp reads through slot 0xA4 of it) and one through
// the object at +0x4C.
//
// Each is `mov ecx,[ecx+N]; mov eax,[ecx]; jmp [eax+K]`: the member goes to
// ecx and the stack words of our caller -- whatever their number -- stay
// where they are for the slot's own `ret`, and its answer stays in eax. The
// bodies below compile to the same loads and one bare `jmp`, so the slot's
// arity does not enter; the declared slot type says no more than that.

namespace nfs::ai {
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

// A slot of the member, entered with the member in ecx.
using Relay405330Fn = void NFS_THISCALL(void* self);

// 0x00405330, 11 bytes. Slot 0x0C of the body at +0xD0. Thiscall, the
// stack is the slot's.
void NFS_THISCALL BodySlotC_405330(void* self) {
    void* const body = At<void*>(self, 0xd0u);
    Slot<Relay405330Fn>(body, 0xcu)(body);
}

// 0x00405340, 11 bytes. Slot 0x08 of the body at +0xD0.
void NFS_THISCALL BodySlot8_405340(void* self) {
    void* const body = At<void*>(self, 0xd0u);
    Slot<Relay405330Fn>(body, 0x8u)(body);
}

// 0x00405350, 11 bytes. Slot 0x04 of the body at +0xD0.
void NFS_THISCALL BodySlot4_405350(void* self) {
    void* const body = At<void*>(self, 0xd0u);
    Slot<Relay405330Fn>(body, 0x4u)(body);
}

// 0x00405360, 14 bytes. Slot 0xA4 of the body at +0xD0.
void NFS_THISCALL BodySlotA4_405360(void* self) {
    void* const body = At<void*>(self, 0xd0u);
    Slot<Relay405330Fn>(body, 0xa4u)(body);
}

// 0x00406DC0, 8 bytes. Slot 0x48 of the object at +0x4C. Placement by the
// unit (zAI.obj): nothing refers to it.
void NFS_THISCALL MemberSlot48_406dc0(void* self) {
    void* const member = At<void*>(self, 0x4cu);
    Slot<Relay405330Fn>(member, 0x48u)(member);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00405330, nfs::ai::BodySlotC_405330);
NFS_DIAGNOSTIC_CODE(0x00405330, nfs::ai::BodySlotC_405330);
NFS_BIND_CODE(0x00405340, nfs::ai::BodySlot8_405340);
NFS_DIAGNOSTIC_CODE(0x00405340, nfs::ai::BodySlot8_405340);
NFS_BIND_CODE(0x00405350, nfs::ai::BodySlot4_405350);
NFS_DIAGNOSTIC_CODE(0x00405350, nfs::ai::BodySlot4_405350);
NFS_BIND_CODE(0x00405360, nfs::ai::BodySlotA4_405360);
NFS_DIAGNOSTIC_CODE(0x00405360, nfs::ai::BodySlotA4_405360);
NFS_BIND_CODE(0x00406dc0, nfs::ai::MemberSlot48_406dc0);
NFS_DIAGNOSTIC_CODE(0x00406dc0, nfs::ai::MemberSlot48_406dc0);
