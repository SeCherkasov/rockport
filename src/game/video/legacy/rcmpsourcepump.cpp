#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// An RCMP movie-player helper reached from 0x007F7BBA and
// RCMP::AV_PLAYER::GetFirstFrame (0x007F7FCD); belongs next to
// video/rcmpavplayer.cpp.

namespace nfs::video {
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

// The callback at +0xC: cdecl, three stack words (this, the word at +0x8,
// the address of +0x4).
using Fill7f9ad3Fn = void(void* self, unsigned context, void* slot);
// Slot +0x8 of the object at +0x18: thiscall, `ret 0x4` (the original
// tail-jumps into it with its own stack word in place).
using Forward7f9ad3Fn = unsigned NFS_THISCALL(void* self, unsigned argument);

// 0x007F9AD3, 54 bytes. Without an object at +0x18: when +0x4 is empty
// the callback +0xC is asked to fill it; with +0x18 still empty the answer
// is zero. With the object, its slot +0x8 answers for the one stack word.
// Thiscall, `ret 0x4`.
unsigned NFS_THISCALL EnsureThenForward_7f9ad3(void* self, unsigned argument) {
    if (At<void*>(self, 0x18) == nullptr) {
        if (At<unsigned>(self, 0x4) == 0) {
            At<Fill7f9ad3Fn*>(self, 0xc)(
                self, At<unsigned>(self, 0x8),
                static_cast<unsigned char*>(self) + 0x4);
        }
        if (At<void*>(self, 0x18) == nullptr) {
            return 0;
        }
    }
    void* const object = At<void*>(self, 0x18);
    return Slot<Forward7f9ad3Fn>(object, 0x8)(object, argument);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f9ad3, nfs::video::EnsureThenForward_7f9ad3);
NFS_DIAGNOSTIC_CODE(0x007f9ad3, nfs::video::EnsureThenForward_7f9ad3);
