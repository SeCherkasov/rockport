#include "core/hook.h"
#include "core/original.h"

// Unreferenced leaves over the SmackableTrigger flag (car/smackabletrigger.cpp
// clears and sets bit 8 of the owner's +0x10 at 0x00667FB0 and 0x00667FC0):
// the query next to them, and the disable reached through a trigger held at
// +0xD0 of an owner among the car physics helpers.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00667FD0, 18 bytes. Whether bit 8 of the owner's +0x10 is set; 1 or 0
// in full eax (the original writes al only). Thiscall, `ret`.
unsigned NFS_THISCALL IsEnabled_667fd0(void* self) {
    return (At<unsigned>(At<void*>(self, 0x0), 0x10) >> 8) & 1u;
}

// 0x0066B1B0, 20 bytes. With a trigger at +0xD0, bit 8 of its owner's
// +0x10 cleared (as 0x00667FB0 does); nothing without one. Thiscall, `ret`.
void NFS_THISCALL DisableTrigger_66b1b0(void* self) {
    void* const trigger = At<void*>(self, 0xd0);
    if (trigger == nullptr) {
        return;
    }
    At<unsigned>(At<void*>(trigger, 0x0), 0x10) &= 0xfffffeffu;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00667fd0, nfs::car::IsEnabled_667fd0);
NFS_DIAGNOSTIC_CODE(0x00667fd0, nfs::car::IsEnabled_667fd0);
NFS_BIND_CODE(0x0066b1b0, nfs::car::DisableTrigger_66b1b0);
NFS_DIAGNOSTIC_CODE(0x0066b1b0, nfs::car::DisableTrigger_66b1b0);
