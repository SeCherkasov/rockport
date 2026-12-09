#include "core/hook.h"
#include "core/original.h"

// Sound path slot readiness query (EA library unit 22), called from the
// condition interpreter 0x0082EFB0 (audio/lib22helpers2.cpp).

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

// Slot 0x1C of the helper at +0x12C: thiscall, no stack words, answers
// eax (the same slot is called at 0x0082E67E and 0x0082E9DD with nothing
// pushed, and eax tested afterwards).
using HelperReady82e350Fn = int NFS_THISCALL(void* self);

// 0x0082E350, 32 bytes. With a non-negative word at +0x11C answers 0;
// otherwise tail-calls slot 0x1C of the helper at +0x12C and answers what
// it answers. Cdecl, one word, bare `ret`.
int QueryReady_82e350(void* entry) {
    if (At<int>(entry, 0x11c) >= 0) {
        return 0;
    }
    void* const helper = At<void*>(entry, 0x12c);
    return Slot<HelperReady82e350Fn>(helper, 0x1c)(helper);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082e350, nfs::audio::QueryReady_82e350);
NFS_DIAGNOSTIC_CODE(0x0082e350, nfs::audio::QueryReady_82e350);
