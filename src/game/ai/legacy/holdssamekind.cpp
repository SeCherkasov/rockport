#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// HoldsSameKind, zAI.obj.

namespace nfs::ai {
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

// 0x00431DC0. The argument's first word is read before the branch on the
// held pointer, which is the order the original keeps: `mov ecx,[esp+0x4]; mov
// ecx,[ecx]` stands between the test and the branch that uses it.
bool NFS_THISCALL HoldsSameKindBody_431dc0(
    const void* self, const void* const* key) {
    const void* const holder = At<const void*>(self, 0x6c);
    if (holder == nullptr) {
        return false;
    }
    const void* const held = At<const void*>(holder, 0x4);
    // This load is required even when the holder contains a null pointer.
    const void* const wanted = *reinterpret_cast<const void* const volatile*>(key);
    if (held == nullptr) {
        return false;
    }
    return At<const void*>(held, 0x38) == wanted;
}

// The original does not touch EDX; callers may carry a value through it.
NFS_KEEP_EDX_THISCALL_R(1, bool, HoldsSameKind_431dc0,
                       (const void* self, const void* const* key),
                       HoldsSameKindBody_431dc0)

}  // namespace nfs::ai

NFS_BIND_CODE(0x00431dc0, nfs::ai::HoldsSameKind_431dc0);
NFS_DIAGNOSTIC_CODE(0x00431dc0, nfs::ai::HoldsSameKind_431dc0);
