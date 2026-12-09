#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



namespace nfs::shape4 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The base takes a kind of its own before the three arguments, and the vtable
// is written over the object once it is back.
template <unsigned Kind, auto Vtable>
void* NFS_THISCALL ConstructFour(void* self, void* a, void* b, void* c) {
    ::nfs::CodeAt<void NFS_THISCALL(void*, unsigned, void*, void*, void*)>(0x00589600u)(self, Kind, a, b, c);
    At<unsigned>(self, 0) = Vtable.Address();
    return self;
}

// The field is freed and cleared; an empty field is left alone
template <unsigned Field, unsigned Free>
void NFS_THISCALL FreeFieldTagged(void* self) {
    void* held = At<void*>(self, Field);
    if (held == nullptr) {
        return;
    }
    CodeAt<void(void*)>(Free)(held);
    At<void*>(self, Field) = nullptr;
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x005209e0, nfs::shape4::ConstructFour<0x32u, NFS_COPY_LOCATION(rdata_0089C5F4)>);
NFS_DIAGNOSTIC_CODE(0x005209e0, nfs::shape4::ConstructFour<0x32u, NFS_COPY_LOCATION(rdata_0089C5F4)>);
NFS_BIND_CODE(0x00521040, nfs::shape4::ConstructFour<0x10u, NFS_COPY_LOCATION(rdata_0089C76C)>);
NFS_DIAGNOSTIC_CODE(0x00521040, nfs::shape4::ConstructFour<0x10u, NFS_COPY_LOCATION(rdata_0089C76C)>);
NFS_BIND_CODE(0x00521140, nfs::shape4::ConstructFour<0x10u, NFS_COPY_LOCATION(rdata_0089C76C, 0x38)>);
NFS_DIAGNOSTIC_CODE(0x00521140, nfs::shape4::ConstructFour<0x10u, NFS_COPY_LOCATION(rdata_0089C76C, 0x38)>);
NFS_BIND_CODE(0x00521240, nfs::shape4::ConstructFour<0x10u, NFS_COPY_LOCATION(rdata_0089C76C, 0x70)>);
NFS_DIAGNOSTIC_CODE(0x00521240, nfs::shape4::ConstructFour<0x10u, NFS_COPY_LOCATION(rdata_0089C76C, 0x70)>);
NFS_BIND_CODE(0x00521350, nfs::shape4::ConstructFour<0x32u, NFS_COPY_LOCATION(rdata_0089C76C, 0xa8)>);
NFS_DIAGNOSTIC_CODE(0x00521350, nfs::shape4::ConstructFour<0x32u, NFS_COPY_LOCATION(rdata_0089C76C, 0xa8)>);
NFS_BIND_CODE(0x0078de90, nfs::shape4::FreeFieldTagged<0x73cu, 0x56c6e0u>);
NFS_DIAGNOSTIC_CODE(0x0078de90, nfs::shape4::FreeFieldTagged<0x73cu, 0x56c6e0u>);

}  // namespace
