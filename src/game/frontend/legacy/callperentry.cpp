#include "game/frontend/input/joy_input.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/frontend/storage/fixed_cell_pools.h"

namespace nfs::shape13 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A method called once for every entry the object says it holds, always with
// the same argument. The count is read again on each turn, as the original
// reads it: the call is free to change it, and one of the two constants passed
// is -1, which reads like a request to take entries away.
template <unsigned Field, unsigned Value, unsigned Target>
void NFS_THISCALL CallPerEntry(void* self) {
    for (unsigned i = 0; i < At<unsigned>(self, Field); ++i) {
        CodeAt<void NFS_THISCALL(void*, unsigned)>(Target)(self, Value);
    }
}

// A destructor with the deleting half attached. The base runs either way; the
// low bit of the argument says whether the storage goes back as well, and then
// the first slot of the object's own table runs before the block is returned to
// the pool the global names. The object comes back out, as every deleting
// destructor MSVC wrote does.
template <unsigned Base, auto Pool, auto Release>
void* NFS_THISCALL DestroyMaybeFree(void* self, unsigned flags) {
    CodeAt<void NFS_THISCALL(void*)>(Base)(self);
    if ((flags & 1u) != 0) {
        (*reinterpret_cast<void(NFS_THISCALL**)(void*, unsigned)>(
            At<unsigned char*>(self, 0)))(self, 0u);
        Release(reinterpret_cast<::nfs::frontend::FEFixedCellPool*>(Pool.Address()), self);
    }
    return self;
}

unsigned NFS_STDCALL SendJoyInputCommand(unsigned argument) {
    return CodeAt<unsigned NFS_THISCALL(void*, unsigned)>(0x00514b90u)(
        ::nfs::frontend::CurrentJoyInputSlot(), argument);
}

template <auto Object, unsigned Target>
unsigned NFS_STDCALL GlobalMethodTwo(unsigned a, unsigned b) {
    return CodeAt<unsigned NFS_THISCALL(void*, unsigned, unsigned)>(
        Target)(*reinterpret_cast<void**>(Object.Address()), a, b);
}

}  // namespace nfs::shape13

namespace {

NFS_BIND_CODE(0x00516590, nfs::shape13::GlobalMethodTwo<NFS_COPY_LOCATION(bss_0091CFA8), 0x585320u>);
NFS_DIAGNOSTIC_CODE(0x00516590, nfs::shape13::GlobalMethodTwo<NFS_COPY_LOCATION(bss_0091CFA8), 0x585320u>);
NFS_BIND_CODE(0x00516860, nfs::shape13::SendJoyInputCommand);
NFS_DIAGNOSTIC_CODE(0x00516860, nfs::shape13::SendJoyInputCommand);
NFS_BIND_CODE(0x005c06b0, nfs::shape13::DestroyMaybeFree<0x5bf190u, NFS_COPY_LOCATION(bss_0091DD0C), &nfs::frontend::FEFixedCellPool::ReleaseTracks>);
NFS_DIAGNOSTIC_CODE(0x005c06b0, nfs::shape13::DestroyMaybeFree<0x5bf190u, NFS_COPY_LOCATION(bss_0091DD0C), &nfs::frontend::FEFixedCellPool::ReleaseTracks>);

}  // namespace
