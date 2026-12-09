#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A global built on first use, with a byte beside it saying whether that has
// happened. Nothing here is guarded against a second thread; neither is the
// original.
template <auto Flag, auto Slot, auto Text, unsigned Count,
          unsigned Size>
void CreateOnce() {
    if (*reinterpret_cast<unsigned char*>(Flag.Address()) != 0) {
        return;
    }
    *reinterpret_cast<void**>(Slot.Address()) =
        ::nfs::CodeAt<void*(unsigned, unsigned, unsigned, unsigned)>(0x004662e0u)(
            Size, Count, Text.Address(), 0u);
    *reinterpret_cast<unsigned char*>(Flag.Address()) = 1;
}

// A field of the object the argument points at.
template <unsigned Field>
unsigned FieldOf(void* object) {
    return At<unsigned>(object, Field);
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x004454a0, nfs::shape5::CreateOnce<
    NFS_COPY_LOCATION(data_0090D9B4), NFS_COPY_LOCATION(data_0090D9B0), NFS_COPY_LOCATION(rdata_00893368), 0x51u, 0x3cu>);
NFS_DIAGNOSTIC_CODE(0x004454a0, nfs::shape5::CreateOnce<
    NFS_COPY_LOCATION(data_0090D9B4), NFS_COPY_LOCATION(data_0090D9B0), NFS_COPY_LOCATION(rdata_00893368), 0x51u, 0x3cu>);
NFS_BIND_CODE(0x00447af0, nfs::shape5::CreateOnce<
    NFS_COPY_LOCATION(data_0090DA84), NFS_COPY_LOCATION(data_0090DA80), NFS_COPY_LOCATION(rdata_008935F4), 0x8u, 0x28u>);
NFS_DIAGNOSTIC_CODE(0x00447af0, nfs::shape5::CreateOnce<
    NFS_COPY_LOCATION(data_0090DA84), NFS_COPY_LOCATION(data_0090DA80), NFS_COPY_LOCATION(rdata_008935F4), 0x8u, 0x28u>);
NFS_BIND_CODE(0x0045f160, nfs::shape5::FieldOf<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x0045f160, nfs::shape5::FieldOf<0x2cu>);

}  // namespace
