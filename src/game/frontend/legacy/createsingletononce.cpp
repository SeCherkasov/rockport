#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"

// CreateSingletonOnce, zFe2.obj.

namespace nfs::shape34 {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Shape 3. The C runtime's allocation behind the relay, and the class's own
// constructor, which answers with the object.
using OperatorNewFn = void*(unsigned);
using CtorFn = void* NFS_THISCALL(void*);

constexpr unsigned kOperatorNew = 0x007c66d0u;

}  // namespace

// ---------------------------------------------------------------------------
// Shape 3.
// ---------------------------------------------------------------------------

template <unsigned Size, unsigned Ctor, auto Slot>
void* CreateSingletonOnce() {
    void*& kept = Global<void*>(Slot.Address());
    if (kept == nullptr) {
        void* const block = CodeAt<OperatorNewFn>(kOperatorNew)(Size);
        kept = block == nullptr ? nullptr : CodeAt<CtorFn>(Ctor)(block);
    }
    return kept;
}

}  // namespace nfs::shape34

NFS_BIND_CODE(0x00597c10,
            nfs::shape34::CreateSingletonOnce<0x10u, 0x0058e9c0u, NFS_COPY_LOCATION(bss_0091CF48)>);
NFS_DIAGNOSTIC_CODE(0x00597c10,
            nfs::shape34::CreateSingletonOnce<0x10u, 0x0058e9c0u, NFS_COPY_LOCATION(bss_0091CF48)>);
