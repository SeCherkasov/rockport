#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a2c7c.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::shape6 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A wider object with the same recognisable word in two fields.
template <auto Vtable, unsigned A, unsigned B, unsigned C>
void* NFS_THISCALL ConstructPoisonWide(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A2C7C*>(self);
    obj->field_4 = 0xabadcafeu;
    obj->field_8 = 0xabadcafeu;
    obj->field_c = 0u;
    obj->field_10 = 0u;
    obj->field_0 = Vtable.Address();
    At<unsigned>(self, A) = 0u;
    At<unsigned>(self, B) = 0u;
    At<unsigned>(self, C) = 0u;
    return self;
}
// Whether the argument stands one record in front of the end of a list the
// object keeps. An empty list answers for a null argument instead.
template <unsigned Field, unsigned Inner>
unsigned char NFS_THISCALL IsEndOf(void* self, const void* value) {
    void* last = At<void*>(At<void*>(self, Field), Inner);
    if (last == nullptr) {
        return value == nullptr ? 1 : 0;
    }
    return value == static_cast<unsigned char*>(last) - 4 ? 1 : 0;
}


}  // namespace nfs::shape6

namespace {

NFS_BIND_CODE(0x0059ba80, nfs::shape6::IsEndOf<0x2cu, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x0059ba80, nfs::shape6::IsEndOf<0x2cu, 0x4u>);
NFS_BIND_CODE(0x0059bab0, nfs::shape6::IsEndOf<0x30u, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x0059bab0, nfs::shape6::IsEndOf<0x30u, 0x8u>);
NFS_BIND_CODE(0x005b06f0, nfs::shape6::ConstructPoisonWide<NFS_COPY_LOCATION(rdata_008A2C68, 0x14), 0x14u, 0x18u, 0x1cu>);
NFS_DIAGNOSTIC_CODE(0x005b06f0, nfs::shape6::ConstructPoisonWide<NFS_COPY_LOCATION(rdata_008A2C68, 0x14), 0x14u, 0x18u, 0x1cu>);

}  // namespace
