#include "game/memory/pools/slotpool.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/audio/original_data/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::memory {
}  // namespace nfs::memory

namespace nfs::shape14 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A singly linked list hanging off field 0x10 and chained through field 4,
// walked with one call per node. The original peels the first turn out of the
// loop; the peeling is the compiler's and not the program's, so it is not
// repeated here. Only the called function differs between the copies.
template <unsigned Target>
void NFS_THISCALL CallEachInList(void* self) {
    for (void* node = At<void*>(self, 0x10); node != nullptr;
         node = At<void*>(node, 4)) {
        CodeAt<void NFS_THISCALL(void*)>(Target)(node);
    }
}

// The same wrapper around the other of the two targets.
template <auto Global>
void* OverwriteFirstAdapter(void*) {
    return reinterpret_cast<::nfs::memory::SlotPool*>(*reinterpret_cast<void**>(Global.Address()))->Allocate();
}

}  // namespace nfs::shape14

namespace {

NFS_BIND_CODE(0x004d9540, nfs::shape14::CallEachInList<0x4d8ef0u>);
NFS_DIAGNOSTIC_CODE(0x004d9540, nfs::shape14::CallEachInList<0x4d8ef0u>);
NFS_BIND_CODE(0x006fedd0, nfs::shape14::OverwriteFirstAdapter<NFS_COPY_LOCATION(bss_00911F58)>);
NFS_DIAGNOSTIC_CODE(0x006fedd0, nfs::shape14::OverwriteFirstAdapter<NFS_COPY_LOCATION(bss_00911F58)>);

}  // namespace
