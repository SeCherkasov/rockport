#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/ai/navigation/current_gps.h"

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

}  // namespace

namespace nfs::frontend {

// 0x0041AD00 -- whether the object behind the global at 0x0090D8E4 holds
// anything at +0x74. The answer is a byte: the original builds it with
// `setne` and hands back `al` alone.
bool GPS_IsEngaged() {
    void* const owner = *::nfs::Opaque(&ai::CurrentGpsSlot());
    if (owner == nullptr) {
        return false;
    }
    return At<void*>(owner, 0x74u) != nullptr;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0041ad00, nfs::frontend::GPS_IsEngaged);
NFS_DIAGNOSTIC_CODE(0x0041ad00, nfs::frontend::GPS_IsEngaged);
