#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/csis_class.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL ReleaseOneReference(void* self);
}  // namespace nfs::audio



// Csis::Class, unassigned_22.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00831182, 40 bytes. Walks the callback chain at +0xC: each node holds
// the next node at +0, a cdecl callback at +8 and its datum at +0xC; the
// next link and the datum are read before the call, which gets the owner
// and the datum (two pops at 0x00831198). Then drops one reference
// (0x00830EAB, thiscall, `ret`) and answers 0. thiscall, no stack words,
// `ret`.
using Callback831182Fn = void(void* owner, void* datum);
using Release831182Fn = void NFS_THISCALL(void* self);

int NFS_THISCALL ReleaseChain_831182(void* self) {
    auto* const csis_class = static_cast<Csis_Class*>(self);
    void* node = csis_class->field_c;
    if (node != nullptr) {
        do {
            void* const datum = At<void*>(node, 0xc);
            void* const next = At<void*>(node, 0x0);
            At<Callback831182Fn*>(node, 0x8)(self, datum);
            node = next;
        } while (node != nullptr);
    }
    ::nfs::Named<Release831182Fn>(&::nfs::audio::ReleaseOneReference)(self);
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00831182, nfs::audio::ReleaseChain_831182);
NFS_DIAGNOSTIC_CODE(0x00831182, nfs::audio::ReleaseChain_831182);
