#include "game/memory/pools/fast_memory.h"
#include "game/frontend/input/joy_input.h"
#include "game/frontend/career/rival_career_flow.h"
#include "core/original_data/location.h"
#include "game/frontend/storage/frontend_heap.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/engine/frontend_controller.h"
#include "game/frontend/map/chopped_minimap_cache.h"
#include "game/message/queues/actionqueue.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::message {
void NFS_THISCALL Destroy_6466b0(void* self);
}  // namespace nfs::message



// ReleaseHolder, ShutdownOnline, zFe.obj.

namespace nfs::memory {
struct FastMem;
void HeapFree(void* block);
void NFS_THISCALL FastMemFree(FastMem* self, void* block, unsigned size,
                              const char* tag);
}  // namespace nfs::memory

namespace nfs::shape4 {
template <auto Slot>
void ReleaseGlobalSlot();
}  // namespace nfs::shape4

namespace nfs::shape15 {
template <auto Global, auto Target>
void ReleaseGlobal();
}  // namespace nfs::shape15

namespace nfs::sweep48 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using SelfFn = void NFS_THISCALL(void* self);                             // ret
using OperatorDeleteFn = int (void* block);

inline void Delete(void* block) {
    ::nfs::memory::runtime::Release(block);
}

}  // namespace


// ---------------------------------------------------------------------
// 0x0054EBC0 -- take the online subsystem down; the mirror of 0x0054EA80.
// Two of the releases go through a vtable: slot 0 with 1 (the deleting
// destructor) for ds:0x0091CA48, and slot +0x64 with 1 for ds:0x0091CAD4.
// The 0x28C-byte sub-object of ds:0x0091CAD0 came from gFastMem and goes
// back there -- 0x00925B30 is the pool and 0x28C the size the original
// passes, not a header field. The ds:0x0091CADC pair is exactly the body of
// 0x0054EA40 and is reached by name.
// ---------------------------------------------------------------------
void ShutdownOnline_54ebc0() {
    using DeleteSlotFn = void NFS_THISCALL(void* self, int flag);

    frontend::RivalCareerFlow::ReleaseStorage();

    void* holder = ::nfs::frontend::CurrentJoyInputSlot();
    frontend::RivalCareerFlow::ClearShared();
    if (holder != nullptr) {
        void* owned = At<void*>(holder, 0x00);
        if (owned != nullptr) {
            reinterpret_cast<::nfs::message::ActionQueue*>(owned)->Destroy();
            ::nfs::memory::FastMemFree(
                reinterpret_cast<::nfs::memory::FastMem*>(NFS_AT(fastMemoryPool)), owned,
                0x28c, nullptr);
            At<void*>(holder, 0x00) = nullptr;
        }
        Delete(holder);
    }

    void* screens = NFS_OBJ(bss_0091CFA8);
    ::nfs::frontend::CurrentJoyInputSlot() = nullptr;
    if (screens != nullptr) {
        ::nfs::CodeAt<SelfFn>(0x0056fd30u)(screens);
        Delete(screens);
    }

    void* flagged = NFS_OBJ(bss_0091CAD4);
    NFS_OBJ(bss_0091CFA8) = nullptr;
    if (flagged != nullptr) {
        void** slots = At<void**>(flagged, 0x00);
        reinterpret_cast<DeleteSlotFn*>(slots[0x64 / 4])(flagged, 1);
    }
    NFS_OBJ(bss_0091CAD4) = nullptr;

    ::nfs::shape4::ReleaseGlobalSlot<NFS_COPY_LOCATION(bss_0091D21C)>();
    frontend::FEController::ReleaseCurrent();
    ::nfs::shape15::ReleaseGlobal<NFS_COPY_LOCATION(bss_0091CF2C), &::nfs::memory::HeapFree>();
    ::nfs::frontend::FrontEndHeap::Release();

    void* pair = NFS_OBJ(bss_0091CB20, .field_00);
    if (pair != nullptr) {
        NFS_OBJ(bss_0091CB20, .field_00) = nullptr;
        Delete(At<void*>(pair, 0x34));
        Delete(pair);
    }

    ::nfs::frontend::ChoppedMinimapCache::ReleaseSharedStorage();

    void* record = NFS_OBJ(bss_0091CAE0);
    if (record != nullptr) {
        Delete(record);
        NFS_OBJ(bss_0091CAE0) = nullptr;
    }
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x0054ebc0, nfs::sweep48::ShutdownOnline_54ebc0);
NFS_DIAGNOSTIC_CODE(0x0054ebc0, nfs::sweep48::ShutdownOnline_54ebc0);
