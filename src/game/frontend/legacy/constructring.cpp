#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a2c78.h"

namespace nfs::shape6 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A constructor whose object holds a ring: the two ends of it point at the ring
// itself while it is empty.
template <auto Vtable>
void* NFS_THISCALL ConstructRing(void* self) {
    unsigned char* ring = static_cast<unsigned char*>(self) + 0xc;
    *reinterpret_cast<unsigned char**>(ring) = ring;
    *reinterpret_cast<unsigned char**>(ring + 4) = ring;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned char>(self, 0x28) = 1;
    At<unsigned>(self, 0x0) = Vtable.Address();
    return self;
}

// A wider object with the same recognisable word in two fields.
template <auto Vtable, unsigned A, unsigned B, unsigned C>
void* NFS_THISCALL ConstructPoisonWide(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A2C78*>(self);
    obj->field_4 = 0xabadcafeu;
    obj->field_8 = 0xabadcafeu;
    At<unsigned>(self, 0xc) = 0u;
    obj->field_10 = 0u;
    obj->field_0 = Vtable.Address();
    At<unsigned>(self, A) = 0u;
    At<unsigned>(self, B) = 0u;
    At<unsigned>(self, C) = 0u;
    return self;
}

}  // namespace nfs::shape6

namespace {

NFS_BIND_CODE(0x0052c4f0, nfs::shape6::ConstructRing<NFS_COPY_LOCATION(rdata_0089D344, 0x14)>);
NFS_DIAGNOSTIC_CODE(0x0052c4f0, nfs::shape6::ConstructRing<NFS_COPY_LOCATION(rdata_0089D344, 0x14)>);
NFS_BIND_CODE(0x0053e160, nfs::shape6::ConstructRing<NFS_COPY_LOCATION(rdata_0089E134, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0053e160, nfs::shape6::ConstructRing<NFS_COPY_LOCATION(rdata_0089E134, 0x10)>);
NFS_BIND_CODE(0x005b0570, nfs::shape6::ConstructPoisonWide<NFS_COPY_LOCATION(rdata_008A2C68, 0x10), 0x18u, 0x1cu, 0x20u>);
NFS_DIAGNOSTIC_CODE(0x005b0570, nfs::shape6::ConstructPoisonWide<NFS_COPY_LOCATION(rdata_008A2C68, 0x10), 0x18u, 0x1cu, 0x20u>);

}  // namespace
