#include "core/hook.h"
#include "core/original.h"

// A slot of the rigid body table 0x008AC448 (entries 159 and 197), whose
// constructors (car/rigidbody.cpp 0x006B59F0, car/behaviorhelpers7.cpp)
// plant 0x008AC390 at +0x48. Slot 4 of that table is 0x00670DF0
// (`mov eax,[ecx-0x14]; ret`, no stack words), which proves the tail
// jump below carries no stack words.

// car/physicsobject2.cpp.
namespace nfs::car {
void* NFS_THISCALL ForwardToBody_670620(void* self, unsigned word);
}  // namespace nfs::car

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

// Slot 0xC of the member at +0x74: the original pushes nothing for it.
using Notify68cf70Fn = void NFS_THISCALL(void* self);
// Slot 0x4 of the +0x48 table (0x00670DF0): no words, answer in eax.
using Owner68cf70Fn = void* NFS_THISCALL(void* self);

// 0x0068CF70, 22 bytes. Calls slot 0xC of the member at +0x74, then goes
// on (tail jump) to slot 0x4 of the member at +0x48 and answers what it
// answers. Thiscall, no stack words.
void* NFS_THISCALL Forward_68cf70(void* self) {
    void* const notified = &At<unsigned char>(self, 0x74);
    Slot<Notify68cf70Fn>(notified, 0xc)(notified);
    void* const member = &At<unsigned char>(self, 0x48);
    return Slot<Owner68cf70Fn>(member, 0x4)(member);
}


// Slot 0x8C of the object's own table, as 0x0068BB30 calls it: one word,
// popped by the callee -- the caller's `ret 0x8` straight after the call
// reads its return address where it left it, so the slot must take the
// word off. The answer in eax is passed on.
using Slot8c68bb30Fn = unsigned NFS_THISCALL(void* self, unsigned word);

// 0x0068BB30, 16 bytes (entry 97 of the glued table 0x008AC448; its twin
// 0x0068BB40, byte for byte, is entry 98). Hands the first of its two
// words to its own slot 0x8C; the second word is not read. Thiscall,
// `ret 0x8`.
unsigned NFS_THISCALL Relay_68bb30(void* self, unsigned word,
                                   [[maybe_unused]] unsigned unused) {
    return Slot<Slot8c68bb30Fn>(self, 0x8c)(self, word);
}


}  // namespace nfs::car

NFS_BIND_CODE(0x0068cf70, nfs::car::Forward_68cf70);
NFS_DIAGNOSTIC_CODE(0x0068cf70, nfs::car::Forward_68cf70);
NFS_BIND_CODE(0x0068bb30, nfs::car::Relay_68bb30);
NFS_DIAGNOSTIC_CODE(0x0068bb30, nfs::car::Relay_68bb30);
NFS_BIND_CODE(0x0068bb40, nfs::car::Relay_68bb30);
NFS_DIAGNOSTIC_CODE(0x0068bb40, nfs::car::Relay_68bb30);
// 0x00669770, 15 bytes: `mov eax,[ecx]; call [eax+0x54]; mov edx,[eax];
// mov ecx,eax; jmp [edx+0xA8]`, instruction for instruction
// ForwardToBody_670620, whose built body ends on the same tail jump with
// the stack word put back where it was.
NFS_BIND_CODE(0x00669770, nfs::car::ForwardToBody_670620);
NFS_DIAGNOSTIC_CODE(0x00669770, nfs::car::ForwardToBody_670620);
