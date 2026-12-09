#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Build_4f41b0(void* self);
}  // namespace nfs::audio



// Front-end music track object (SFXObj_PFEATrax) and its sibling states.

namespace nfs::audio {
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

// 0x004F43D0, 8 bytes. Builds the state held at +0x28 (0x004F41B0,
// thiscall, no stack words). Dead in the retail build. thiscall, no stack
// words, tail jump.
using Build4f43d0Fn = void NFS_THISCALL(void* state);

void NFS_THISCALL BuildHeld_4f43d0(void* self) {
    ::nfs::Named<Build4f43d0Fn>(&::nfs::audio::Build_4f41b0)(At<void*>(self, 0x28));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f43d0, nfs::audio::BuildHeld_4f43d0);
NFS_DIAGNOSTIC_CODE(0x004f43d0, nfs::audio::BuildHeld_4f43d0);
