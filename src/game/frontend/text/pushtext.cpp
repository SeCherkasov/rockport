#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/fengine.h"

namespace nfs::frontend {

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

// 0x005B7BB0. The text copied into the next of sixteen slots of 0x100 bytes at
// +0x4148, and a refusal once all sixteen are taken. The copy is the walk MSVC
// expanded inline, one byte at a time and through the terminator.
bool NFS_THISCALL PushText(void* self, const char* text) {
    auto* const obj = static_cast<::nfs::frontend::FEngine*>(self);
    const int taken = obj->field_4144;
    if (taken == 0x10) {
        return false;
    }
    obj->field_4144 = taken + 1;
    char* slot = reinterpret_cast<char*>(self) + 0x4148 + taken * 0x100;
    const char* source = text;
    for (;;) {
        source = ::nfs::Opaque(source);
        const char letter = *source;
        *slot = letter;
        if (letter == '\0') {
            break;
        }
        ++source;
        ++slot;
    }
    return true;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b7bb0, nfs::frontend::PushText);
NFS_DIAGNOSTIC_CODE(0x005b7bb0, nfs::frontend::PushText);
