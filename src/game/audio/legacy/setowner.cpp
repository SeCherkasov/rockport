#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// SetOwner, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004AC330, 21 bytes. Stores the argument at +0x10 and, when non-null,
// sets its word +0x3C to one. Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL SetOwner_4ac330(void* self, void* owner) {
    At<void*>(self, 0x10u) = owner;
    if (owner != nullptr) {
        At<unsigned>(owner, 0x3cu) = 1u;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ac330, nfs::audio::SetOwner_4ac330);
NFS_DIAGNOSTIC_CODE(0x004ac330, nfs::audio::SetOwner_4ac330);
