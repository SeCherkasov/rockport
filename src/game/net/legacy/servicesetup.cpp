#include "game/string/byte_string.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
int SetSecure_851bd0(void* record, int mode);;
using SetSecure_851bd0Fn = int(void* record, int mode);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Create the counted network object with its allocation pair and two names.
// Reporting session creation belongs to ReportingSessions.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The `rep stos` both bodies clear their block with. At -O3 a loop here
// becomes a call to memset, and the original makes no call there.
inline void ZeroWords(void* destination, unsigned words) {
    void* to = destination;
    unsigned count = words;
    unsigned value = 0;
    __asm__ __volatile__("rep stosl"
                         : "+D"(to), "+c"(count), "+a"(value)
                         :
                         : "memory");
}

// 0x0078AF30, ours: a counted allocation.
// 0x0083A630, ours: copy at most size-1 bytes and terminate.
// 0x00851950 and 0x00851BD0, both ours.
using OpenFn = void*(unsigned size);
using ArmFn = int (void* handle, int flag);

}  // namespace

// ---------------------------------------------------------------------------
// 0x008476E0. cdecl, four stack arguments, plain `ret`.
//
// The first two are the allocation pair kept at +0x00 and +0x04, and either of
// them missing throws BOTH away for the defaults -- the original does not mix a
// caller's half with a default half. The last two are names, each copied into
// sixty-four bytes of the block, at +0x534 and +0x574.
//
// The block is 0xF80 bytes and is cleared whole before anything is written
// into it. What is set afterwards, beyond the pair and the two names: the
// handle 0x00851950 opens for 0x8000 bytes at +0x0C, armed through 0x00851BD0
// when it came back; bit 8 of the word at +0x8C4; and the hundred at +0x1C.
//
// The two stores at the end are written in the original's order -- the word at
// +0x8C4 is read, then +0x1C is stored, and only then does the modified word
// go back -- because that is the order the disassembly has and nothing here
// depends on it being otherwise.
void* Create_8476e0(void* allocate, void* release, const char* first,
                    const char* second) {
    if (allocate == nullptr || release == nullptr) {
        allocate = ::nfs::OpaqueAt<void>(CodeAddress(0x0078af00u));
        release = reinterpret_cast<void*>(&::nfs::memory::HeapFree);
    }

    void* const self = ::nfs::memory::AllocateNetworkBlock(0xf80u);
    if (self == nullptr) {
        return nullptr;
    }
    ZeroWords(self, 0x3e0u);

    At<void*>(self, 0x00) = allocate;
    At<void*>(self, 0x04) = release;

    ::nfs::str::bytes::CopyTerminated(reinterpret_cast<char*>(Bytes(self,
                                                                    0x534)),
                                       0x40, first);
    ::nfs::str::bytes::CopyTerminated(reinterpret_cast<char*>(Bytes(self,
                                                                    0x574)),
                                       0x40, second);

    void* const handle = ::nfs::CodeAt<OpenFn>(0x00851950u)(0x8000u);
    At<void*>(self, 0x0c) = handle;
    if (handle != nullptr) {
        ::nfs::Named<::nfs::net::SetSecure_851bd0Fn>(&::nfs::net::SetSecure_851bd0)(handle, 0);
    }

    const unsigned flags = At<unsigned>(self, 0x8c4) | 0x100u;
    At<unsigned>(self, 0x1c) = 0x64u;
    At<unsigned>(self, 0x8c4) = flags;
    return self;
}


}  // namespace nfs::net

NFS_BIND_CODE(0x008476e0, nfs::net::Create_8476e0);
NFS_DIAGNOSTIC_CODE(0x008476e0, nfs::net::Create_8476e0);
