#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089dcac.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::frontend

namespace nfs::sweep18 {

}  // namespace nfs::sweep18

namespace nfs::shape34 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape34

namespace nfs::sweep14 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00535CD0. Same shape as Construct_52c4d0, different vtable and
// end-of-record values (-1 / 0 instead of 0 / 0).
void NFS_THISCALL Construct_535cd0(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_0089DCAC*>(self);
    void** const node = &obj->field_c;
    node[0] = node;
    node[1] = node;
    obj->field_14 = 1;
    obj->field_0 = NFS_AT(rdata_0089DCAC);  // vtable
    obj->field_18 = 0xffffffffu;
    obj->field_1c = 0;
}

}  // namespace nfs::sweep14

NFS_BIND_CODE(0x00535cd0, nfs::sweep14::Construct_535cd0);
NFS_DIAGNOSTIC_CODE(0x00535cd0, nfs::sweep14::Construct_535cd0);
