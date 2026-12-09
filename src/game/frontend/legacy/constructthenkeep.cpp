#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/frontend/legacy/class_0089dbc4.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::shape3 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Two of the three arguments go into the base call and the third is kept in a
// field. Which is which differs between copies, so the three positions are
// parameters: the original reads them off three different stack offsets.
template <unsigned Target, auto Vtable, unsigned Field, unsigned Left,
          unsigned Right, unsigned Kept>
void* NFS_THISCALL ConstructThenKeep(void* self, void* a, void* b, void* c) {
    auto* const obj = static_cast<::nfs::frontend::Class_0089DBC4*>(self);
    void* in[3] = {a, b, c};
    CodeAt<void NFS_THISCALL(void*, void*, void*)>(Target)(
        self, in[Left], in[Right]);
    obj->field_0 = Vtable.Address();
    At<void*>(self, Field) = in[Kept];
    return self;
}

}  // namespace nfs::shape3

namespace {

NFS_BIND_CODE(0x00534540, nfs::shape3::ConstructThenKeep<0x52c360u, NFS_COPY_LOCATION(rdata_0089DBB0, 0x14), 0x18u, 0x0u, 0x2u, 0x1u>);
NFS_DIAGNOSTIC_CODE(0x00534540, nfs::shape3::ConstructThenKeep<0x52c360u, NFS_COPY_LOCATION(rdata_0089DBB0, 0x14), 0x18u, 0x0u, 0x2u, 0x1u>);

}  // namespace
