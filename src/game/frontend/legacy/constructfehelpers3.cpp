#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089e148.h"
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

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::sweep18

namespace nfs::sweep14 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0053E190. Same shape again, at different offsets (+0x38/+0x3c instead
// of +0x18/+0x1c) and both trailing values set instead of cleared.
void NFS_THISCALL Construct_53e190(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_0089E148*>(self);
    void** const node = &obj->field_c;
    node[0] = node;
    node[1] = node;
    obj->field_14 = 1;
    obj->field_0 = NFS_AT(rdata_0089E134, 0x14);  // vtable
    obj->field_38 = 0xffffffffu;
    obj->field_3c = 1;
}

}  // namespace nfs::sweep14

namespace nfs::shape34 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape34

NFS_BIND_CODE(0x0053e190, nfs::sweep14::Construct_53e190);
NFS_DIAGNOSTIC_CODE(0x0053e190, nfs::sweep14::Construct_53e190);
