#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "core/hook.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
void AIVehicle::AttachOwnerListeners(void* const* owner) {
    using Find = void* NFS_THISCALL(void*, unsigned);
    void* const first = driver::Cell<void* volatile>(this, 0xbc);
    // Native holds the incoming owner across both lookups, but reloads its registry.
    asm volatile("" : "+r"(owner) : : "memory");
    if (first == nullptr) {
        void* const found = Named<Find>(&stl::SortedFindValue8)(
            driver::Cell<void* volatile>(const_cast<void**>(owner), 4), CodeAddress(0x4038c0));
        if (found != nullptr) field_bc = found;
    }
    if (driver::Cell<void* volatile>(this, 0xc0) == nullptr) {
        void* const found = Named<Find>(&stl::SortedFindValue8)(
            driver::Cell<void* volatile>(const_cast<void**>(owner), 4), CodeAddress(0x4038d0));
        if (found != nullptr) field_c0 = found;
    }
}
void AIVehicle::DetachOwnerListeners(const void* record) {
    const void* const first = driver::Cell<void* volatile>(this, 0xbc);
    bool removeFirst;
    if (record == nullptr || first == nullptr) removeFirst = record == first;
    else {
        const unsigned target = driver::Cell<volatile unsigned>(const_cast<void*>(record), 4);
        asm volatile("" : : : "memory");
        removeFirst = target == driver::Cell<volatile unsigned>(const_cast<void*>(first), 4);
    }
    if (removeFirst) driver::Cell<void* volatile>(this, 0xbc) = nullptr;
    const void* const second = driver::Cell<void* volatile>(this, 0xc0);
    bool removeSecond;
    if (record == nullptr || second == nullptr) removeSecond = record == second;
    else {
        // Native reads the held target first only in this second comparison.
        const unsigned target = driver::Cell<volatile unsigned>(const_cast<void*>(second), 4);
        asm volatile("" : : : "memory");
        removeSecond = target == driver::Cell<volatile unsigned>(const_cast<void*>(record), 4);
    }
    if (removeSecond) driver::Cell<void* volatile>(this, 0xc0) = nullptr;
}
void NFS_THISCALL AIVehicle_OnOwnerAttached(void* self, void* const* owner) {
    static_cast<AIVehicle*>(self)->AttachOwnerListeners(owner);
}
void NFS_THISCALL AIVehicle_OnOwnerDetached(void* self, const void* record) {
    static_cast<AIVehicle*>(self)->DetachOwnerListeners(record);
}
}
NFS_BIND_CODE(0x414f70, nfs::ai::AIVehicle_OnOwnerAttached);
NFS_DIAGNOSTIC_CODE(0x414f70, nfs::ai::AIVehicle_OnOwnerAttached);
NFS_BIND_CODE(0x408370, nfs::ai::AIVehicle_OnOwnerDetached);
NFS_DIAGNOSTIC_CODE(0x408370, nfs::ai::AIVehicle_OnOwnerDetached);
