#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/message/legacy/class_008a6a5c.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// LowerHeldBit, zMain.obj.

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

// 0x00621590. Bit eight of the word at +0x10 of the object held at +0x08 put
// down, between the two tables the original lays at +0x00 on the way through.
// Both writes stand: the write through the held pointer may reach the same
// place, so neither may be dropped.
void NFS_THISCALL LowerHeldBit_621590(void* self) {
    auto* const obj = static_cast<Class_008A6A5C*>(self);
    void* const held = obj->field_8;
    obj->field_0 = NFS_AT(rdata_008A6A44, __builtin_offsetof(::nfs::copy::Rdata_008A6A44, field_18));
    if (held != nullptr) {
        At<unsigned>(held, 0x10) &= 0xfffffeffu;
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00621590, nfs::message::LowerHeldBit_621590);
NFS_DIAGNOSTIC_CODE(0x00621590, nfs::message::LowerHeldBit_621590);
