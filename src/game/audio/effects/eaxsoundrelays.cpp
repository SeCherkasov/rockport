#include "core/hook.h"
#include "core/original.h"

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

// A slot entered with its object in ecx.
using VirtualVoidCall = void NFS_THISCALL(void* self);

// 0x004DC290, 5 bytes. Slot 0x38 of `this`, from the tables 0x00899500
// (three times), 0x008995C8 and 0x00899610. Thiscall, the stack is the
// slot's.
void NFS_THISCALL OwnSlot38_4dc290(void* self) {
    Slot<VirtualVoidCall>(self, 0x38u)(self);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004dc290, nfs::audio::OwnSlot38_4dc290);
NFS_DIAGNOSTIC_CODE(0x004dc290, nfs::audio::OwnSlot38_4dc290);
