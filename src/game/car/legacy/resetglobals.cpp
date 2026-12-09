#include "core/hook.h"
#include "game/sim/object_lists.h"
#include "core/original_data/location.h"
#include "game/car/original_data/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The object is stepped back to the start of the record that holds it, and a
// null stays a null. What it is handed to is a fixed object, addressed by its
// own address rather than through a pointer.
template <unsigned Offset, auto Global, unsigned Target>
unsigned NFS_THISCALL ShiftThenCall(void* self) {
    void* record = self == nullptr
                       ? nullptr
                       : static_cast<unsigned char*>(self) - Offset;
    return CodeAt<unsigned NFS_THISCALL(void*, void*)>(Target)(
        reinterpret_cast<void*>(Global.Address()), record);
}

// Whether the byte in the field is set, as a whole word.
template <unsigned Field>
unsigned NFS_THISCALL ByteIsSet(void* self) {
    return At<unsigned char>(self, Field) != 0 ? 1u : 0u;
}

// Whether the field is empty, as a whole word.
template <unsigned Field>
unsigned FieldIsZero(void* object) {
    return At<unsigned>(object, Field) == 0u ? 1u : 0u;
}

// Three globals put back to their starting state; the middle one starts at all
// ones rather than at zero. The zero the original clears with stays in eax.
template <auto First, auto Second, auto Third>
unsigned ResetGlobals() {
    *reinterpret_cast<unsigned*>(First.Address()) = 0u;
    *reinterpret_cast<unsigned*>(Second.Address()) = 0xffffffffu;
    *reinterpret_cast<unsigned*>(Third.Address()) = 0u;
    return 0u;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x00668f70, nfs::shape5::FieldIsZero<0x10u>);
NFS_DIAGNOSTIC_CODE(0x00668f70, nfs::shape5::FieldIsZero<0x10u>);
NFS_BIND_CODE(0x00672200, nfs::shape5::ResetGlobals<NFS_COPY_LOCATION(bss_009261C0), NFS_COPY_LOCATION(bss_009261C0, 0x4), NFS_COPY_LOCATION(bss_009261C0, 0x8)>);
NFS_DIAGNOSTIC_CODE(0x00672200, nfs::shape5::ResetGlobals<NFS_COPY_LOCATION(bss_009261C0), NFS_COPY_LOCATION(bss_009261C0, 0x4), NFS_COPY_LOCATION(bss_009261C0, 0x8)>);
NFS_BIND_CODE(0x00672b20, nfs::shape5::ResetGlobals<NFS_COPY_LOCATION(bss_009261C0), NFS_COPY_LOCATION(bss_009261C0, 0x4), NFS_COPY_LOCATION(bss_009261C0, 0x8)>);
NFS_DIAGNOSTIC_CODE(0x00672b20, nfs::shape5::ResetGlobals<NFS_COPY_LOCATION(bss_009261C0), NFS_COPY_LOCATION(bss_009261C0, 0x4), NFS_COPY_LOCATION(bss_009261C0, 0x8)>);
NFS_BIND_CODE(0x00672b40, nfs::shape5::ResetGlobals<NFS_COPY_LOCATION(bss_009261C0), NFS_COPY_LOCATION(bss_009261C0, 0x4), NFS_COPY_LOCATION(bss_009261C0, 0x8)>);
NFS_DIAGNOSTIC_CODE(0x00672b40, nfs::shape5::ResetGlobals<NFS_COPY_LOCATION(bss_009261C0), NFS_COPY_LOCATION(bss_009261C0, 0x4), NFS_COPY_LOCATION(bss_009261C0, 0x8)>);
NFS_BIND_CODE(0x0067ff50, nfs::shape5::ShiftThenCall<0x48u, nfs::sim::VehicleListLocation{}, 0x67da60u>);
NFS_DIAGNOSTIC_CODE(0x0067ff50, nfs::shape5::ShiftThenCall<0x48u, nfs::sim::VehicleListLocation{}, 0x67da60u>);
NFS_BIND_CODE(0x00688110, nfs::shape5::ByteIsSet<0xb1u>);
NFS_DIAGNOSTIC_CODE(0x00688110, nfs::shape5::ByteIsSet<0xb1u>);

}  // namespace
