#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// A relay into the audio object kept at 0x009C29A8 (the other readers of
// that word are audio/voiceproperty.cpp, audio/registrytick.cpp and
// audio/streamfactory.cpp).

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

// Slot 0x10 of the object at 0x009C29A8: the object in ecx; whatever stack
// words our caller left pass through the tail jump untouched, and so does
// the answer in eax.
using Slot82e370Fn = unsigned NFS_THISCALL(void* self);

// 0x0082E370, 18 bytes. No object at 0x009C29A8 answers 0; otherwise a
// bare tail jump through slot 0x10 of its table. The empty path ends on a
// plain `ret`, so the caller cleans: cdecl, `ret`.
unsigned Relay_82e370() {
    void* const object = NFS_OBJ(bss_009C29A8);
    if (object == nullptr) {
        return 0u;
    }
    return Slot<Slot82e370Fn>(object, 0x10u)(object);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082e370, nfs::audio::Relay_82e370);
NFS_DIAGNOSTIC_CODE(0x0082e370, nfs::audio::Relay_82e370);
