#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#include "core/hook.h"
#include "game/net/transport/datagram_record.h"
#include "game/net/transport/datagramtransportprefix.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/field.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::net {

namespace {

template <class T>
inline T ReadAt(unsigned address) {
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address),
                     sizeof value);
    return value;
}

// The zero fill the original writes as `rep stosl`. It has to stay that
// instruction: at -O3 a written-out loop becomes a call to memset, and the original makes
// no call there.
inline void ZeroWords(void* destination, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(0u)
                     : "memory", "cc");
}

// 0x00850D40 takes the object in esi and never writes it -- `mov [esi+0x7c],eax`
// is the first thing it does with it -- so it cannot be reached with a plain
// call. This is the thunk the project keeps for exactly that: the argument is
// put in esi and nothing is forwarded on the stack.
NFS_PASS_ESI_CDECL_R(0, void, EnrollTransport, (void*), 0x00850d40u)

}  // namespace

// 0x00851720. Makes a UDP transport: 0xFC bytes from 0x0078AF30, cleared with
// `rep stosl` over 0x3F words -- which is the whole block and not a prefix of
// it -- and then filled in.
//
// The first fourteen words are the object's own dispatch table, written into
// the object rather than pointed at. Slot 0 is 0x00851720, this very function:
// the object carries the way to make another of itself. They are written as the
// game's addresses and not as our names on purpose -- if any of the fourteen is
// ever replaced, by us or by a plugin next door, the `E9` at the address is
// what has to be honoured, and only the address reaches it.
//
// The four characters and the terminator at +0x4C come from 0x008C7064, the
// literal "UDP ", copied as a word and then a byte exactly as the original
// copies them.
//
// The two buffers use `(size + 0x13) & 0x7FFC` for their stride. The config
// setter bounds the input to 14..526 bytes including the header, so the stride
// fits the fixed record buffers; the validated positive counts produce the
// byte totals beside the allocations at +0xA0 and +0xC4.
//
// A null block leaves at once with zero in eax, before any of that.
void* MakeUdpTransport_851720(unsigned datagram, unsigned sendCount,
                              unsigned receiveCount) {
    // SetLimit_83e5e0 supplies datagram sizes in [14, 526] after adding the
    // 14-byte header. Reject invalid raw settings before allocating the owner
    // or computing a ring stride/span.
    if (datagram < 14u || datagram > 526u || sendCount == 0u ||
        receiveCount == 0u) {
        return nullptr;
    }

    const unsigned span = (datagram + 0x13u) & 0x7ffcu;
    if (span < sizeof(DatagramRecordHeader) || span == 0u ||
        sendCount > 0x7fffffffu / span ||
        receiveCount > 0x7fffffffu / span) {
        return nullptr;
    }

    unsigned char* const self =
        static_cast<unsigned char*>(::nfs::memory::AllocateNetworkBlock(0xfcu));
    if (self == nullptr) {
        return nullptr;
    }

    ZeroWords(self, 0x3fu);
    auto* const transport = reinterpret_cast<DatagramTransportPrefix*>(self);

    ::nfs::StoreWord(self, 0x00, CodeAddress(0x00851720u));
    ::nfs::StoreWord(self, 0x04, reinterpret_cast<unsigned>(&DestroyTransport_850de0));
    ::nfs::StoreWord(self, 0x08, CodeAddress(0x00850ea0u));
    ::nfs::StoreWord(self, 0x0c, CodeAddress(0x00850eb0u));
    ::nfs::StoreWord(self, 0x10, CodeAddress(0x00851410u));
    ::nfs::StoreWord(self, 0x14, reinterpret_cast<unsigned>(&ResetTransport_851020));
    ::nfs::StoreWord(self, 0x18, CodeAddress(0x00851550u));
    ::nfs::StoreWord(self, 0x1c, reinterpret_cast<unsigned>(&ResetTransport_851020));
    ::nfs::StoreWord(self, 0x20, CodeAddress(0x00850e60u));
    ::nfs::StoreWord(self, 0x24, CodeAddress(0x00851160u));
    ::nfs::StoreWord(self, 0x28, CodeAddress(0x008511a0u));
    ::nfs::StoreWord(self, 0x2c, CodeAddress(0x008511b0u));
    ::nfs::StoreWord(self, 0x30, CodeAddress(0x00851360u));
    ::nfs::StoreWord(self, 0x34, CodeAddress(0x008513c0u));

    ::nfs::StoreWord(self, 0x4c, ReadAt<unsigned>(NFS_AT(rdata_008C7064)));
    self[0x50] = ReadAt<unsigned char>(NFS_AT(rdata_008C7064, 0x4));

    const unsigned sendBytes = span * sendCount;
    transport->record_stride_9c = static_cast<int>(span);
    transport->record_ring_bytes_a0 = static_cast<int>(sendBytes);
    transport->record_ring_ac = static_cast<unsigned char*>(
        ::nfs::memory::AllocateNetworkBlock(sendBytes));
    if (transport->record_ring_ac == nullptr) {
        ::nfs::memory::HeapFree(self);
        return nullptr;
    }

    const unsigned receiveBytes = span * receiveCount;
    transport->send_stride_c0 = static_cast<int>(span);
    transport->send_ring_bytes_c4 = static_cast<int>(receiveBytes);
    transport->send_ring_d4 = static_cast<unsigned char*>(
        ::nfs::memory::AllocateNetworkBlock(receiveBytes));
    if (transport->send_ring_d4 == nullptr) {
        ::nfs::memory::HeapFree(
            transport->record_ring_ac);
        ::nfs::memory::HeapFree(self);
        return nullptr;
    }

    ::nfs::StoreWord(self, 0x80, 0u);
    ::nfs::StoreWord(self, 0x48, 0u);
    ::nfs::StoreWord(self, 0x84, 0u);
    ::nfs::StoreWord(self, 0x88, 0u);
    ::nfs::StoreWord(self, 0x8c, 0u);
    ::nfs::StoreWord(self, 0x90, 0u);
    ::nfs::StoreWord(self, 0x94, 1u);
    ::nfs::StoreWord(self, 0x98, 0u);

    EnrollTransport(self);
    return self;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00851720, nfs::net::MakeUdpTransport_851720);
NFS_DIAGNOSTIC_CODE(0x00851720, nfs::net::MakeUdpTransport_851720);
