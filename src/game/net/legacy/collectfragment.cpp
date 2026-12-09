#include "game/net/sessions/online_manager_storage.h"
#include "game/containers/linked_list.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int TakeFragment_792300(void* wire, void* list);
void PackQueuedBitBlocks_794420(void* writer, void* list);
}  // namespace nfs::net


// Band F: 0x00797390.

namespace nfs::net {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern containers::RingLinks fragmentCollectorRing __asm__("fragmentCollectorRing");
#endif

namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

containers::RingLinks* RingStorage() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<containers::RingLinks*>(0x009B5A94u);
#else
    return &fragmentCollectorRing;
#endif
}

// The one ring this body works on. Unlike the four-slot tables of
// `net/fragmentring.cpp` and `net/fragmentring1.cpp`, it is a single function
// static: eight bytes of links at 0x009B5A94 and the MSVC guard word at
// 0x009B5A9C beside them. The first entry sets bit zero of the guard, links
// the ring to itself, and hands the destructor thunk at 0x0088F040 to
// 0x007C5DF0, which is the game's `atexit`.
constexpr auto kGuard = NFS_DATA_LOCATION(bss_009B5A9C);

// 0x009B0FA0 -- the same collector object the two ring bodies hand their
// decoded work to.
constexpr auto kCollector = NFS_DATA_LOCATION(onlineManagerStorage);

void* Ring() {
    auto* const ring = RingStorage();
    if ((Global<unsigned char>(NFS_LOCATION_ADDRESS(kGuard)) & 1u) == 0u) {
        Global<unsigned>(NFS_LOCATION_ADDRESS(kGuard)) |= 1u;
        auto& links = *static_cast<volatile containers::RingLinks*>(ring);
        links.next = ring;
        links.previous = ring;
        ::nfs::runtime::ExitRegistry::RegisterAtExit(
            [] { RingStorage()->ClearRuntimeNodes(); });
    }
    return ring;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00797390 -- put one wire buffer's fragment into the static ring and, when
// that completed the ring, decode it and hand it to the collector.
//
// cdecl, one stack word, bare `ret` at 0x00797440. The buffer is read at
// [esp+0x414] behind the `sub esp,0x410` of the prologue, which is entry
// esp + 4, and nothing above it is ever touched.
//
// The middle is the middle of `net/fragmentring1.cpp` word for word:
//
//   0x00792300(buffer, ring)          adds the fragment and answers 1 in al
//                                     when the ring is now complete -- the
//                                     original tests `cmp al,1`, a byte
//                                     comparison, and so does this
//   0x00794420(&work, ring)            fills the 1032-byte local from the ring
//   0x0078A3A0(&work, &value, 0x20)    reads the leading word out of it
//   0x00761A80(value, work) on 0x009B0FA0, thiscall, `ret 8`
//
// The byte at work+0x408 set to 1 at 0x00797402 is the compiler's own record
// that the local was constructed -- al is still 1 there, which is where the
// value comes from -- and the two words at work+0x400 and work+0x404 cleared
// just above it are the same bookkeeping. They are written because the
// original writes them into the same frame the callee reads.
//
// What this body does NOT do, and its two ring siblings do, is take the ring
// apart afterwards: there is no free loop and no clearing of the head. The
// ring is a static and its destructor is the thunk handed to `atexit` above,
// so it outlives the call by construction. That is the original's shape and it
// is reproduced as it stands.
void CollectFragment_797390(void* buffer) {
    void* const ring = Ring();

    const int complete =
        ::nfs::Named<int(void*, void*)>(&::nfs::net::TakeFragment_792300)(buffer, ring);
    if (static_cast<unsigned char>(complete) != 1) {
        return;
    }

    unsigned value = 0u;
    BitStreamRecord work;

    work.payload[0x000] = 0u;
    work.field_400 = 0u;
    work.field_404 = 0u;
    work.field_408 = 1u;

    ::nfs::Named<void(void*, void*)>(&::nfs::net::PackQueuedBitBlocks_794420)(&work, ring);

    ::nfs::net::BitStreamRecord::Read(
        &work, &value, 0x20);

    ::nfs::CodeAt<void NFS_THISCALL(void*, unsigned, void*)>(0x00761a80u)(
        reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kCollector)), value, &work);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00797390, nfs::net::CollectFragment_797390);
NFS_DIAGNOSTIC_CODE(0x00797390, nfs::net::CollectFragment_797390);
