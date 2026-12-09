#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/race/racers/racerslot.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory



// EnsureNumberedView, zWorld2.obj.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x00465A70 Heap_Alloc(size, flags) -- cdecl, two arguments, `ret`.
using HeapAllocFn = void*(unsigned size, unsigned flags);
// 0x00760B20 -- thiscall, three stack arguments, `ret 0xC`.
using BuildViewFn = void NFS_THISCALL(void* self, unsigned index, void* a,
                                      void* b);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00761700 -- make sure the numbered view exists, and either build it or
// update the one already there.
//
// thiscall, four stack arguments, `ret 0x10`. The second is never read; the
// views live in the array at +0x08 and the count of live ones is the byte at
// +0x18.
//
// A missing view is 0x1268 bytes from the heap with flags 8, built by
// 0x00760B20 from the index and the last two arguments. The original read
// through a null allocation result at +0x1144; this implementation returns on
// an invalid index or allocation failure before that access. The base is pinned
// so the compiler cannot decide the read is unreachable and drop the stores
// around it.
//
// A view that already exists is only touched when its byte at +0x1154 says so,
// and then four words are copied from the last argument to +0x1156, an offset
// that is not word-aligned. That is deliberate on the original's part -- a
// packed record -- and unaligned word stores are what x86 does anyway.
// ---------------------------------------------------------------------------
void NFS_THISCALL EnsureNumberedView_761700(void* self, unsigned index,
                                            void*, void* a, void* b) {
    if (index >= ::nfs::race::kRacerSlotCount) {
        return;
    }

    OnlineManager::PruneFinishedParticipants(self);

    void* view = At<void*>(self, 0x08 + 4u * index);
    if (view != nullptr) {
        if (At<unsigned char>(view, 0x1154) != 0) {
            unsigned char* const out = static_cast<unsigned char*>(view) + 0x1156;
            At<unsigned>(out, 0x00) = At<unsigned>(b, 0x00);
            At<unsigned>(out, 0x04) = At<unsigned>(b, 0x04);
            At<unsigned>(out, 0x08) = At<unsigned>(b, 0x08);
            At<unsigned>(out, 0x0c) = At<unsigned>(b, 0x0c);
        }
        return;
    }

    view = ::nfs::Named<HeapAllocFn>(&::nfs::memory::HeapAlloc)(0x1268, 8);
    if (view == nullptr) {
        At<void*>(self, 0x08 + 4u * index) = nullptr;
        return;
    }

    ::nfs::CodeAt<BuildViewFn>(0x00760b20u)(view, index, a, b);
    __asm__("" : "+r"(view));
    At<void*>(self, 0x08 + 4u * index) = view;
    if (At<unsigned>(view, 0x1144) != 1) {
        At<unsigned>(view, 0x1144) = 1;
    }
    ++static_cast<OnlineManager*>(self)->field_18;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00761700, nfs::net::EnsureNumberedView_761700);
NFS_DIAGNOSTIC_CODE(0x00761700, nfs::net::EnsureNumberedView_761700);
