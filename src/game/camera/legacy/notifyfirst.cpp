#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// NotifyFirst, zCamera.obj.

namespace nfs::camera {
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

// 0x004712D0, 57 bytes. Hands `subject` to the first listener on its list
// at +0x44 (the node sits 4 bytes into the listener) through the
// listener's slot 0xC (thiscall, one word). An empty list, a null link or
// a null listener does nothing. cdecl, one stack word, bare `ret`.
using Notify4712d0Fn = void NFS_THISCALL(void* listener, void* subject);

void NotifyFirst_4712d0(void* subject) {
    void* const head = &At<unsigned char>(subject, 0x44u);
    unsigned char* const first = At<unsigned char*>(subject, 0x44u);
    if (first == head || first == nullptr ||
        reinterpret_cast<unsigned>(first) == 4u) {
        return;
    }
    void* const listener = first - 4;
    Slot<Notify4712d0Fn>(listener, 0xcu)(listener, subject);
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x004712D0, nfs::camera::NotifyFirst_4712d0);
NFS_DIAGNOSTIC_CODE(0x004712D0, nfs::camera::NotifyFirst_4712d0);
