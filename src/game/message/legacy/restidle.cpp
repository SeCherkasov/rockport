#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/legacy/class_008a6ac0.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x00621840. The object put back to the shape it holds while idle: the table
// at +0x00 swapped for the one the idle shape names, and the bit at +0x22 of
// the record it points at either dropped or raised depending on whether the
// second pointer is set. Both paths leave the record in eax.
void* NFS_THISCALL RestIdle(void* self) {
    auto* const obj = static_cast<nfs::message::Class_008A6AC0*>(self);
    void* const record = obj->field_c;
    obj->field_0 = NFS_AT(rdata_008A6AAC, __builtin_offsetof(::nfs::copy::Rdata_008A6AAC, field_14));
    if (record != nullptr) {
        if (obj->field_8 != nullptr) {
            At<unsigned char>(record, 0x22) &= 0xdfu;
        } else {
            At<unsigned char>(record, 0x22) |= 0x20u;
        }
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
    return record;
}
NFS_BIND_CODE(0x00621840, nfs::message::RestIdle);
NFS_DIAGNOSTIC_CODE(0x00621840, nfs::message::RestIdle);

}  // namespace nfs::message
