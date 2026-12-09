#include <string.h>
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x006EA1C0. The value paired with the key among the count at +0x18 pairs
// from +0xE9C, or all ones when the key is not there.
unsigned NFS_THISCALL LookupPair_6ea1c0(void* self, unsigned key) {
    const int count = At<int>(self, 0x18);
    const unsigned char* entry = static_cast<unsigned char*>(self) + 0xe9c;
    for (int index = 0; index < count; ++index, entry += 8) {
        if (*reinterpret_cast<const unsigned*>(entry) == key) {
            return At<unsigned>(self,
                                0xea0u + static_cast<unsigned>(index) * 8u);
        }
    }
    return 0xffffffffu;
}

// 0x006EEC10. The flags at +0x08 with bit 26 raised. Nothing is stored.
unsigned NFS_THISCALL FlagsWithBit26_6eec10(const void* self) {
    return At<unsigned>(self, 0x8) | 0x4000000u;
}

unsigned NFS_THISCALL FlagsWithBit26FromVehicleInterface(const void* face) {
    return FlagsWithBit26_6eec10(static_cast<const char*>(face) - 0x60);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006ea1c0, nfs::sim::LookupPair_6ea1c0);
NFS_DIAGNOSTIC_CODE(0x006ea1c0, nfs::sim::LookupPair_6ea1c0);
NFS_BIND_CODE(0x006eec10, nfs::sim::FlagsWithBit26_6eec10);
NFS_DIAGNOSTIC_CODE(0x006eec10, nfs::sim::FlagsWithBit26_6eec10);
NFS_BIND_CODE(0x0066aec0, nfs::sim::FlagsWithBit26_6eec10);
NFS_DIAGNOSTIC_CODE(0x0066aec0, nfs::sim::FlagsWithBit26_6eec10);

NFS_BIND_CODE(0x006726e0, nfs::sim::FlagsWithBit26FromVehicleInterface);
NFS_DIAGNOSTIC_CODE(0x006726e0, nfs::sim::FlagsWithBit26FromVehicleInterface);
