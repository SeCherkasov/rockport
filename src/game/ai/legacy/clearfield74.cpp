#include "game/ai/navigation/current_gps.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::b15 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b15

namespace nfs::ai {

// =========================================================== unknown ====

using nfs::b15::At;
using nfs::b15::Global;

// 0x0041ACE0. Clear +0x74 of whatever the pointer at 0x0090D8E4 refers to.
void* ClearField74_41ace0() {
    void* const target = CurrentGpsSlot();
    if (target != nullptr) {
        At<unsigned>(target, 0x74) = 0u;
    }
    return target;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0041ace0, nfs::ai::ClearField74_41ace0);
NFS_DIAGNOSTIC_CODE(0x0041ace0, nfs::ai::ClearField74_41ace0);
