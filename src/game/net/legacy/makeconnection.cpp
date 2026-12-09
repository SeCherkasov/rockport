#include "game/net/transport/session_lock.h"
#include "game/memory/allocation/network_heap.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// One body: 0x0083F420, the constructor of the connection object that
// src/game/net/transport/takepacket.cpp works on -- the ring at +0x194, the read mark at
// +0x198, the running pair at +0x1C and +0x20, and the thirty-two summaries at
// +0x84 are all laid out here. Its one caller in the game is 0x0085C260;
// src/game/net/legacy/relayturn.cpp reaches it as well and already spells it with
// three arguments.
//
// The object is 0x1DC bytes and every one of them is zeroed before anything
// else is written, so only the fields that are not zero are worth reading here.
//
// The driver goes at +0x00 and the caller's second word at +0x04. The ring is
// a block of its own, at least 0x1000 bytes however small the third argument
// is (the comparison is signed, so a negative asks for the floor too), and the
// block and its size go to +0x194 and +0x19C.
//
// The clock is asked once, through slot 0x28 of the driver, and the one answer
// is written to six places at once -- +0x34, +0x50, +0x54, +0x44, +0x40 and
// +0x64 -- which is how every deadline in the object starts out equal.
//
// The thirty-two summaries are seeded rather than zeroed: least, most and mean
// all 0xC8 and the count 1, so the first real measurement pulls a mean that
// starts at two hundred rather than at nothing. They are sixteen-bit fields
// and the original writes them as words.
//
// The driver is not an object with a vtable: the original reads the slot out of
// the driver pointer itself and hands that very pointer over as the first stack
// argument (`push ebp; call DWORD PTR [ebp+0x28]`), which is the flat-table
// shape takepacket.cpp already carries. The last thing done to it is the pair
// at the end: the object is hung on the driver at +0x44 and the callback at
// 0x0083F3A0 is registered through slot 0x20.

namespace nfs::net {

// SessionLock::Initialize (0x0084BCC0) lives in game/net/transport/session_lock.cpp.

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
inline Fn* Slot(void* driver, unsigned offset) {
    return reinterpret_cast<Fn*>(At<void*>(driver, offset));
}

inline void* FillDwords(void* dst, unsigned value, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(dst), "+c"(count)
                     : "a"(value)
                     : "memory");
    return dst;
}

// Slot 0x28 of the driver: what time is it. The same one takepacket.cpp asks.
using AskFn = unsigned(void* driver);

// Slot 0x20 of the driver: take this callback.
using RegisterFn = void(void* driver, void* callback);

constexpr unsigned kObjectSize = 0x1dc;
constexpr unsigned kSmallestRing = 0x1000;
constexpr unsigned kSummaries = 0x84;   // thirty-two of eight bytes
constexpr unsigned kSeed = 0xc8;
constexpr unsigned kCallback = 0x0083f3a0u;

}  // namespace

// 0x0083F420. cdecl, three stack arguments, plain `ret`, and the answer is the
// object.
void* MakeConnection_83f420(void* driver, void* second, int wanted) {
    void* const self = ::nfs::memory::AllocateNetworkBlock(kObjectSize);
    FillDwords(self, 0, kObjectSize / 4);

    At<void*>(self, 0x0) = driver;
    At<void*>(self, 0x4) = second;

    const int size = wanted < static_cast<int>(kSmallestRing)
                         ? static_cast<int>(kSmallestRing)
                         : wanted;
    At<void*>(self, 0x194) = ::nfs::memory::AllocateNetworkBlock(static_cast<unsigned>(size));
    At<int>(self, 0x19c) = size;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;

    const unsigned now = Slot<AskFn>(driver, 0x28)(driver);
    At<unsigned>(self, 0x34) = now;
    At<unsigned>(self, 0x50) = now;
    At<unsigned>(self, 0x54) = now;
    At<unsigned>(self, 0x44) = now;
    At<unsigned>(self, 0x40) = now;
    At<unsigned>(self, 0x64) = now;

    At<unsigned char>(self, 0x78) = 0;
    At<unsigned char>(self, 0x79) = 0;

    for (unsigned slot = 0; slot < 0x20u; ++slot) {
        unsigned short* const summary =
            &At<unsigned short>(self, kSummaries + slot * 8u);
        summary[0] = static_cast<unsigned short>(kSeed);
        summary[1] = static_cast<unsigned short>(kSeed);
        summary[2] = static_cast<unsigned short>(kSeed);
        summary[3] = 1;
    }

    SessionLock::Initialize(static_cast<unsigned char*>(self) + 0x1a0);

    At<void*>(driver, 0x44) = self;
    Slot<RegisterFn>(driver, 0x20)(driver,
        ::nfs::OpaqueAt<void>(CodeAddress(kCallback)));

    At<int>(self, 0x1d8) = 1;
    return self;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083f420, nfs::net::MakeConnection_83f420);
NFS_DIAGNOSTIC_CODE(0x0083f420, nfs::net::MakeConnection_83f420);
