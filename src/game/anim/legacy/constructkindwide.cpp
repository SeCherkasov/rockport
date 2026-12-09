#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"

namespace nfs::shape6 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A constructor with two fields at all ones and a kind written last.
template <auto Vtable, unsigned Kind>
void* NFS_THISCALL ConstructKindWide(void* self) {
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x0) = Vtable.Address();
    At<unsigned>(self, 0x10) = 0xffffffffu;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x1c) = 0xffffffffu;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x8) = Kind;
    return self;
}

}  // namespace nfs::shape6

namespace {

NFS_BIND_CODE(0x00495050, nfs::shape6::ConstructKindWide<NFS_COPY_LOCATION(animationKind15Dispatch), 0x15u>);
NFS_DIAGNOSTIC_CODE(0x00495050, nfs::shape6::ConstructKindWide<NFS_COPY_LOCATION(animationKind15Dispatch), 0x15u>);
NFS_BIND_CODE(0x00495cf0, nfs::shape6::ConstructKindWide<NFS_COPY_LOCATION(animationKind14Dispatch), 0x14u>);
NFS_DIAGNOSTIC_CODE(0x00495cf0, nfs::shape6::ConstructKindWide<NFS_COPY_LOCATION(animationKind14Dispatch), 0x14u>);

}  // namespace
