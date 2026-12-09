#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/runtime/exit_registry.h"
#include "game/math/original_data/objects.h"

namespace nfs::memory {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

void NFS_THISCALL FastMem_Init(FastMem* self) { self->Initialize(); }
bool NFS_THISCALL FastMem_Carve(FastMem* self, unsigned size) { return self->Carve(size); }
bool NFS_THISCALL GrowSlab_5ca4f0(void* self, unsigned) { return static_cast<FastMem*>(self)->Grow(); }
void NFS_THISCALL FastMemFree(FastMem* self, void* block, unsigned size, const char* tag) {
    self->Free(block, size, tag);
}
void* NFS_THISCALL Reallocate_5d2a50(FastMem* self, void* block, unsigned size, unsigned wanted, const char* tag) {
    return self->Reallocate(block, size, wanted, tag);
}
void* Reference_5d0530() {
    if ((*::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_0091DFC0)) & 1u) == 0) {
        NFS_OBJ(bss_0091DFC0) |= 1u;
        NFS_OBJ(bss_0091DFBC) = NFS_AT_INT(rdata_008A34D8, __builtin_offsetof(::nfs::copy::Rdata_008A34D8, field_04));
    }
    return ::nfs::OpaqueAt<void>(NFS_AT_INT(bss_0091DFBC));
}

unsigned __attribute__((thiscall)) FastMem::ShutdownIfAllocated(FastMem* self) {
    Slab* const slab = static_cast<volatile FastMem*>(self)->slab;
    if (slab == nullptr) {
        return 0;
    }
    return ShutdownWithReply(self, reinterpret_cast<unsigned>(slab));
}

unsigned FastMem::ShutdownGlobalIfAllocated() {
    return ShutdownIfAllocated(&Global());
}

namespace {
void ShutdownFastMemAtExit() {
    (void)FastMem::ShutdownGlobalIfAllocated();
}

int RegisterFastMemShutdown() {
    return runtime::ExitRegistry::RegisterAtExit(&ShutdownFastMemAtExit);
}
}  // namespace

}  // namespace nfs::memory

NFS_BIND_CODE(0x005d0240, nfs::memory::FastMem_Init);
NFS_DIAGNOSTIC_CODE(0x005d0240, nfs::memory::FastMem_Init);
NFS_BIND_CODE(0x005d03a0, nfs::memory::FastMem_Carve);
NFS_DIAGNOSTIC_CODE(0x005d03a0, nfs::memory::FastMem_Carve);
NFS_BIND_CODE(0x005ca4f0, nfs::memory::GrowSlab_5ca4f0);
NFS_DIAGNOSTIC_CODE(0x005ca4f0, nfs::memory::GrowSlab_5ca4f0);
NFS_BIND_CODE(0x005d0370, nfs::memory::FastMemFree);
NFS_DIAGNOSTIC_CODE(0x005d0370, nfs::memory::FastMemFree);
NFS_BIND_CODE(0x005d2a50, nfs::memory::Reallocate_5d2a50);
NFS_DIAGNOSTIC_CODE(0x005d2a50, nfs::memory::Reallocate_5d2a50);
NFS_BIND_CODE(0x005d0530, nfs::memory::Reference_5d0530);
NFS_DIAGNOSTIC_CODE(0x005d0530, nfs::memory::Reference_5d0530);
NFS_BIND_CODE(0x0088e620, nfs::memory::FastMem::ShutdownGlobalIfAllocated);
NFS_DIAGNOSTIC_CODE(0x0088e620, nfs::memory::FastMem::ShutdownGlobalIfAllocated);

NFS_BIND_CODE(0x00648ec0, nfs::memory::FastMem::ShutdownIfAllocated);
NFS_DIAGNOSTIC_CODE(0x00648ec0, nfs::memory::FastMem::ShutdownIfAllocated);
NFS_BIND_CODE(0x00886bf0, nfs::memory::RegisterFastMemShutdown);
NFS_DIAGNOSTIC_CODE(0x00886bf0, nfs::memory::RegisterFastMemShutdown);
