#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// StateIsAmongThree, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x004DF9D0. One when the state at +0x11C stands at three, four or five.
int NFS_THISCALL StateIsAmongThree_4df9d0(const void* self) {
    const unsigned state = At<unsigned>(self, 0x11c);
    if (state == 3u || state == 4u || state == 5u) {
        return 1;
    }
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004df9d0, nfs::audio::StateIsAmongThree_4df9d0);
NFS_DIAGNOSTIC_CODE(0x004df9d0, nfs::audio::StateIsAmongThree_4df9d0);
