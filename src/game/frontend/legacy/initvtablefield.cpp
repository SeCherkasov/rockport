#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/widgets/feobject.h"

namespace nfs::memory {

void* HeapAlloc(unsigned size, unsigned flags);

}  // namespace nfs::memory

namespace nfs::shape20 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The argument goes first and a part of the object second.
template <unsigned Field, unsigned Target>
void NFS_THISCALL CallWithFieldPtr(void* self, void* value) {
    CodeAt<void(void*, void*)>(Target)(
        value, static_cast<unsigned char*>(self) + Field);
}

// Stood up, given its vtable and one field set to a constant.
template <auto Vtable, unsigned Field, unsigned Value>
void* NFS_THISCALL InitVtableField(void* self) {
    static_cast<::nfs::frontend::FEObject*>(self)->Initialize();
    At<unsigned>(self, 0) = Vtable.Address();
    At<unsigned>(self, Field) = Value;
    return self;
}

template <unsigned Size, auto Global>
void AllocGlobal() {
    *reinterpret_cast<void**>(Global.Address()) = ::nfs::memory::HeapAlloc(Size, 0u);
}

// One of two strings by a test nobody else makes.
template <unsigned Test, auto WhenTrue, auto WhenFalse>
const char* PickText() {
    return reinterpret_cast<const char*>(
        CodeAt<bool()>(Test)() ? WhenTrue.Address() : WhenFalse.Address());
}

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x0056f230, nfs::shape20::CallWithFieldPtr<0x118u, 0x672e00u>);
NFS_DIAGNOSTIC_CODE(0x0056f230, nfs::shape20::CallWithFieldPtr<0x118u, 0x672e00u>);
NFS_BIND_CODE(0x005bc6c0, nfs::shape20::InitVtableField<NFS_COPY_LOCATION(rdata_008A2DEC, 0x18), 0x18u, 0xbu>);
NFS_DIAGNOSTIC_CODE(0x005bc6c0, nfs::shape20::InitVtableField<NFS_COPY_LOCATION(rdata_008A2DEC, 0x18), 0x18u, 0xbu>);
NFS_BIND_CODE(0x005bcc50, nfs::shape20::InitVtableField<NFS_COPY_LOCATION(rdata_008A2DEC, 0x20), 0x18u, 0x3u>);
NFS_DIAGNOSTIC_CODE(0x005bcc50, nfs::shape20::InitVtableField<NFS_COPY_LOCATION(rdata_008A2DEC, 0x20), 0x18u, 0x3u>);
NFS_BIND_CODE(0x0056afd0, nfs::shape20::AllocGlobal<0x3cu, NFS_COPY_LOCATION(bss_0091CF54)>);
NFS_DIAGNOSTIC_CODE(0x0056afd0, nfs::shape20::AllocGlobal<0x3cu, NFS_COPY_LOCATION(bss_0091CF54)>);

NFS_BIND_CODE(0x00517250, nfs::shape20::PickText<0x4fb000u, NFS_COPY_LOCATION(rdata_00897318), NFS_COPY_LOCATION(rdata_0089732C)>);
NFS_DIAGNOSTIC_CODE(0x00517250, nfs::shape20::PickText<0x4fb000u, NFS_COPY_LOCATION(rdata_00897318), NFS_COPY_LOCATION(rdata_0089732C)>);

}  // namespace
