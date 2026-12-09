#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// PastOwnHead, zAI.obj.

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

// 0x00406650. One word past what we point at, or nothing while we point
// nowhere.
void* NFS_THISCALL PastOwnHead(void* self) {
    char* held = At<char*>(self, 0x18);
    return held != nullptr ? held + 4 : nullptr;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00406650, nfs::ai::PastOwnHead);
NFS_DIAGNOSTIC_CODE(0x00406650, nfs::ai::PastOwnHead);

namespace nfs::ai {

void* NFS_THISCALL AIVehicleAttachmentListFromInterface(void* face) {
    return PastOwnHead(static_cast<char*>(face) - 0x0c);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0040fde0, nfs::ai::AIVehicleAttachmentListFromInterface);
NFS_DIAGNOSTIC_CODE(0x0040fde0, nfs::ai::AIVehicleAttachmentListFromInterface);
