#include "game/net/platform/network_clock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// A six-word record stamped with the network tick (0x00852430, ours in
// net/tickrelay.cpp), laid out right after the address helpers of
// net/address.cpp.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00840010, 57 bytes. Clear the six words of `record` (esi), put `kind`
// (edx) at +0x04, the second and third stack words at +0x10 and +0x14, and
// the tick (0x00852430, handed the word at `*source`) at +0x08; the tick is
// the answer. No caller in the image. Register arguments edx and esi, three
// stack words, bare `ret`.
unsigned InitBody_840010(unsigned kind, void* record, unsigned* source,
                         unsigned first, unsigned second) {
    At<unsigned>(record, 0x00) = 0;
    At<unsigned>(record, 0x04) = 0;
    At<unsigned>(record, 0x08) = 0;
    At<unsigned>(record, 0x0c) = 0;
    At<unsigned>(record, 0x10) = 0;
    At<unsigned>(record, 0x14) = 0;
    At<unsigned>(record, 0x04) = kind;
    At<unsigned>(record, 0x10) = first;
    At<unsigned>(record, 0x14) = second;
    const unsigned tick =
        ::nfs::net::ReadEndpointClock(*source);
    At<unsigned>(record, 0x08) = tick;
    return tick;
}

}  // namespace

NFS_TAKE_EDX_ESI_CDECL_R(3, unsigned, Init_840010,
                         ([[maybe_unused]] unsigned kind,
                          [[maybe_unused]] void* record,
                          [[maybe_unused]] unsigned* source,
                          [[maybe_unused]] unsigned first,
                          [[maybe_unused]] unsigned second),
                         InitBody_840010)

}  // namespace nfs::net

NFS_BIND_CODE(0x00840010, nfs::net::Init_840010);
NFS_DIAGNOSTIC_CODE(0x00840010, nfs::net::Init_840010);
