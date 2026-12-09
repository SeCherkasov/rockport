#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/message/legacy/class_008a72ac.h"
#include "core/original_data/location.h"
#include "game/message/original_data/objects.h"

namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Three arguments into three fields, with the size and the table written in
// between them -- a constructor with the fields in the order the compiler chose.
template <auto Vtable>
void* NFS_THISCALL ConstructFive(void* self, void* a, void* b, void* c) {
    auto* const obj = static_cast<::nfs::message::Class_008A72AC*>(self);
    obj->field_8 = a;
    obj->field_4 = 0x20u;
    obj->field_0 = Vtable.Address();
    obj->field_c = b;
    obj->field_10 = c;
    return self;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x00624540, nfs::shape5::ConstructFive<NFS_COPY_LOCATION(rdata_008A729C, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x00624540, nfs::shape5::ConstructFive<NFS_COPY_LOCATION(rdata_008A729C, 0x10)>);

}  // namespace
