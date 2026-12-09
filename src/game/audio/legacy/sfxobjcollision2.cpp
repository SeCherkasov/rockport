#include "core/hook.h"
#include "core/original.h"

// SFXObj_Collision, zEAXSound2.obj: the table at 0x00899704 (stored by the
// constructor at 0x004F623B and 0x004F62B1; the database merges it into
// vtable_00899664, whose [51] is this table's slot 11).

namespace nfs::audio {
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

// 0x004DD320, 5 bytes: `mov eax,[ecx]; jmp [eax+0x20]` -- slot 11 relays to
// the object's own slot 8. The address sits in no other table, so the
// object that reaches it carries the table at 0x00899704, whose slot 8 is
// 0x004E6BC0 (audio/eaxsound2helpers3.cpp): thiscall, no stack words, bare
// `ret`, no answer.
using Release4dd320Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Relay_4dd320(void* self) {
    Slot<Release4dd320Fn>(self, 0x20)(self);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004dd320, nfs::audio::Relay_4dd320);
NFS_DIAGNOSTIC_CODE(0x004dd320, nfs::audio::Relay_4dd320);
