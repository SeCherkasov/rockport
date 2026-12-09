#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/object_lists.h"
#include "core/original_data/location.h"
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

// Whether the field is empty, as a whole word.
template <unsigned Field>
unsigned FieldIsZero(void* object) {
    return At<unsigned>(object, Field) == 0u ? 1u : 0u;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x006eaef0, nfs::shape5::FieldIsZero<0x4u>);
NFS_DIAGNOSTIC_CODE(0x006eaef0, nfs::shape5::FieldIsZero<0x4u>);
NFS_BIND_CODE(0x006eaf40, nfs::shape5::FieldIsZero<0x4u>);
NFS_DIAGNOSTIC_CODE(0x006eaf40, nfs::shape5::FieldIsZero<0x4u>);
NFS_BIND_CODE(0x006eaf50, nfs::shape5::FieldIsZero<0x4u>);
NFS_DIAGNOSTIC_CODE(0x006eaf50, nfs::shape5::FieldIsZero<0x4u>);
NFS_BIND_CODE(0x006eafa0, nfs::shape5::FieldIsZero<0x4u>);
NFS_DIAGNOSTIC_CODE(0x006eafa0, nfs::shape5::FieldIsZero<0x4u>);
NFS_BIND_CODE(0x006f7750, nfs::shape5::ShiftThenCall<0x40u, nfs::sim::ActivityListLocation{}, 0x6f6390u>);
NFS_DIAGNOSTIC_CODE(0x006f7750, nfs::shape5::ShiftThenCall<0x40u, nfs::sim::ActivityListLocation{}, 0x6f6390u>);
NFS_BIND_CODE(0x006f7860, nfs::shape5::ShiftThenCall<0x40u, nfs::sim::EntityListLocation{}, 0x6f64d0u>);
NFS_DIAGNOSTIC_CODE(0x006f7860, nfs::shape5::ShiftThenCall<0x40u, nfs::sim::EntityListLocation{}, 0x6f64d0u>);
NFS_BIND_CODE(0x006f7920, nfs::shape5::ShiftThenCall<0x48u, nfs::sim::ModelListLocation{}, 0x6f6610u>);
NFS_DIAGNOSTIC_CODE(0x006f7920, nfs::shape5::ShiftThenCall<0x48u, nfs::sim::ModelListLocation{}, 0x6f6610u>);

}  // namespace
