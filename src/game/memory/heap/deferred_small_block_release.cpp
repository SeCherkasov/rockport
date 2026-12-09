#include "core/hook.h"
#include "core/original.h"
#include "game/memory/byte_memory.h"
#include "game/memory/runtime_memory.h"
#include "platform/imports.h"

namespace nfs::memory::runtime {
namespace {
struct DeferredSmallBlockState {
    unsigned char* volatile header;
    volatile int headerCount;
    unsigned char* volatile headers;
    volatile unsigned group;
};

constinit DeferredSmallBlockState gDeferred{};

// The comparison image has four independent words, not this C++ record.
inline unsigned char* volatile& DeferredHeader() {
    return gDeferred.header;
}

inline volatile int& DeferredHeaderCount() {
    return gDeferred.headerCount;
}

inline unsigned char* volatile& DeferredHeaderList() {
    return gDeferred.headers;
}

inline volatile unsigned& DeferredGroup() {
    return gDeferred.group;
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using VirtualFree = int NFS_STDCALL(void*, unsigned, unsigned);
using HeapFree = int NFS_STDCALL(void*, unsigned, void*);
}  // namespace

// The native entry (0x007D6670) re-reads deferred state after each system
// call. The header list is separately allocated, with a 0x14-byte stride.
void ReleaseDeferredSmallBlock() {
    if (DeferredHeader() == nullptr) return;

    const unsigned groupOffset = DeferredGroup() << 15;
    void* const groupAddress = At<unsigned char*>(DeferredHeader(), 0xc) + groupOffset;
    (*reinterpret_cast<VirtualFree**>(NFS_IMPORT_AT(VirtualFree)))(
        groupAddress, 0x8000, 0x4000);
    At<unsigned>(DeferredHeader(), 0x8) |= 0x80000000u >> (DeferredGroup() & 31);
    void* const region = At<void*>(DeferredHeader(), 0x10);
    At<unsigned>(region, 0xc4 + DeferredGroup() * 4) = 0;
    --At<signed char>(At<void*>(DeferredHeader(), 0x10), 0x43);
    if (At<signed char>(At<void*>(DeferredHeader(), 0x10), 0x43) == 0) {
        At<unsigned>(DeferredHeader(), 0x4) &= ~1u;
    }
    if (At<unsigned>(DeferredHeader(), 0x8) == 0xffffffffu &&
        DeferredHeaderCount() > 1) {
        void* const freedRegion = At<void*>(DeferredHeader(), 0x10);
        (*reinterpret_cast<HeapFree**>(NFS_IMPORT_AT(HeapFree)))(
            detail::HeapHandle(), 0, freedRegion);
        unsigned char* const header = DeferredHeader();
        const unsigned listSize = static_cast<unsigned>(DeferredHeaderCount()) * 0x14u;
        const unsigned end = listSize + reinterpret_cast<unsigned>(DeferredHeaderList());
        ::nfs::memory::Copy(
            header, header + 0x14,
            end - reinterpret_cast<unsigned>(header + 0x14));
        DeferredHeaderCount() = static_cast<int>(
            static_cast<unsigned>(DeferredHeaderCount()) - 1u);
    }
    DeferredHeader() = nullptr;
}
}  // namespace nfs::memory::runtime

NFS_BIND_CODE(0x007d6670, nfs::memory::runtime::ReleaseDeferredSmallBlock);
NFS_DIAGNOSTIC_CODE(0x007d6670, nfs::memory::runtime::ReleaseDeferredSmallBlock);
