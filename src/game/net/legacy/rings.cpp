#include "game/time/clock.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/transport/session_lock.h"
#include "game/net/sessions/datagram_session_control.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "game/net/transport/datagramtransportprefix.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"

// The three ring-buffer transports of the game's network layer, 0x0084E090 to
// 0x008513C0.
//
// Each of them is one object: a constructor hands out a block, writes a row of
// its own function addresses into the first 0x38 bytes, opens a critical
// section inside itself and allocates two ring buffers; the rows that follow
// take an entry out of a ring, copy its payload to the caller and step the read
// cursor on by a modulus. Three copies of the same design sit side by side --
// one tagged "TCP" (0x0084EB20), one tagged "PRS" (0x0084FAD0) and a third
// whose table 0x00851720 builds -- so the same shape appears three times over
// with the field offsets shifted.
//
// Only part of the run is here. MSVC 7.1 compiled this file with link-time
// code generation and gave many of its internal functions a calling convention
// of its own, passing the object in esi or in edi; neither can be spelled in
// GCC and neither is written below. What is written is the part reached with
// the arguments on the stack, with `this` in ecx, or with the object in eax --
// that last one is regparm(3) with a placeholder for every register the body
// never reads.




namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// `rep movsd` followed by the `rep movsb` tail, the pair every copy in this
// file runs. The two statements share the updated edi/esi, which is why the
// tail lands where the dwords stopped.
inline void MoveBytes(void* dst, const void* src, unsigned count) {
    unsigned dwords = count >> 2;
    unsigned tail = count & 3u;
    __asm__ volatile("rep movsl"
                     : "+D"(dst), "+S"(src), "+c"(dwords)
                     :
                     : "memory");
    __asm__ volatile("rep movsb"
                     : "+D"(dst), "+S"(src), "+c"(tail)
                     :
                     : "memory");
}

// `rep stosd` with a zero, which is how both constructors clear the block they
// have just been given. Written as the instruction rather than as a loop: at
// -O3 a loop over half a kilobyte turns into a call to memset, and the original makes
// no call there.
inline void FillDwordsZero(void* dst, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(dst), "+c"(count)
                     : "a"(0u)
                     : "memory");
}

using TryAcquireFn = int(void*);

constexpr auto kListLock = NFS_DATA_LOCATION(bss_009C3CD8);
constexpr unsigned kDropOne = 0x008505e0u;    // retire one pending record
constexpr auto kPendingFlag = NFS_DATA_LOCATION(bss_009C3880);
constexpr unsigned kPost = 0x008511b0u;

using DropOneFn = int(unsigned);

}  // namespace

// ------------------------------------------------------------- the rings --

// 0x0084E860. Take the entry the read cursor stands on out of the ring at
// +0xB0 and copy its payload to the caller. -7 when the two cursors meet, that
// is when the ring is empty.
//
// The entry carries a word of length at +0x4 and the payload from +0x6; the
// copy is clamped to the caller's limit but the answer is the length the entry
// carries, unclamped. The word at +0x4 is read twice because the original
// reads it twice: once to clamp against and once, after the copy, to answer
// with. The dword at +0x0 goes to the caller's out-parameter when it asked for
// one.
int ReadEntry_84e860(void* self, void* destination, int limit, unsigned* tag) {
    const int read = At<int>(self, 0xac);
    if (read == At<int>(self, 0xa8)) {
        return -7;
    }
    unsigned char* const entry = At<unsigned char*>(self, 0xb0) + read;
    const int length = *reinterpret_cast<const short*>(entry + 4);
    const int count = length < limit ? length : limit;
    MoveBytes(destination, entry + 6, static_cast<unsigned>(count));
    if (tag != nullptr) {
        *tag = *reinterpret_cast<const unsigned*>(entry);
    }
    return *reinterpret_cast<const short*>(entry + 4);
}

// 0x0084E8C0. The same read, and then the read cursor steps on by one slot:
// stride at +0xA0, wrapped by the ring's whole size at +0xA4. The step is
// skipped when the read failed, which is the only thing the sign of the answer
// is used for here.
int ReadEntryThenAdvance_84e8c0(void* self, void* destination, int limit,
                                unsigned* tag) {
    const int taken = ReadEntry_84e860(self, destination, limit, tag);
    if (taken >= 0) {
        At<int>(self, 0xac) =
            (At<int>(self, 0xa0) + At<int>(self, 0xac)) % At<int>(self, 0xa4);
    }
    return taken;
}

// 0x00851360. The third object's read. Its cursors are at +0xA8 and +0xA4 and
// its ring at +0xAC; the entry keeps a dword of length at +0x0, the caller's
// out-parameter at +0x4 and the payload from +0x10.
int ReadEntry_851360(void* self, void* destination, int limit, unsigned* tag) {
    const int read = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, record_read_a8));
    if (read == At<int>(self, __builtin_offsetof(DatagramTransportPrefix, record_write_a4))) {
        return -7;
    }
    unsigned char* const entry = At<unsigned char*>(self, __builtin_offsetof(DatagramTransportPrefix, record_ring_ac)) + read;
    const int length = *reinterpret_cast<const int*>(entry);
    const int count = length < limit ? length : limit;
    MoveBytes(destination, entry + 0x10, static_cast<unsigned>(count));
    if (tag != nullptr) {
        *tag = *reinterpret_cast<const unsigned*>(entry + 4);
    }
    return *reinterpret_cast<const int*>(entry);
}

// 0x008513C0. The third object's step: stride at +0x9C, ring size at +0xA0.
int ReadEntryThenAdvance_8513c0(void* self, void* destination, int limit,
                                unsigned* tag) {
    const int taken = ReadEntry_851360(self, destination, limit, tag);
    if (taken >= 0) {
        At<int>(self, __builtin_offsetof(DatagramTransportPrefix, record_read_a8)) =
            (At<int>(self, __builtin_offsetof(DatagramTransportPrefix, record_stride_9c)) + At<int>(self, __builtin_offsetof(DatagramTransportPrefix, record_read_a8))) % At<int>(self, __builtin_offsetof(DatagramTransportPrefix, record_ring_bytes_a0));
    }
    return taken;
}

// ------------------------------------------------------------ the cursors --

// 0x0084EE40, and 0x0084ECB0 and 0x0084FC70 below it. Three bodies MSVC left
// reachable only through a register convention of its own: the object arrives
// in ecx with the rest of the arguments on the stack and the caller cleans up,
// which is regparm(3) with a placeholder standing in for eax and edx.

// 0x0084EE40. Compare the tag byte the entry under the write cursor carries
// with the one the caller's record carries -- one biased by 0x80 and the other
// by 0xC0, which is how the two ends of this protocol mark a slot -- and step
// the cursor at +0xC0 on when they agree. The answer is what the original
// leaves in eax on each path, which is the difference on the way out and the
// quotient of the step on the way through; nothing is known to read it.
int NFS_REGPARM3 MatchThenAdvance_84ee40(int /*unused_eax*/, int /*unused_edx*/,
                                         void* self, const void* record) {
    const int cursor = At<int>(self, 0xc0);
    const unsigned char* const ring = At<const unsigned char*>(self, 0xc4);
    const int mark = static_cast<int>(ring[cursor + 8]) - 0x80;
    const int wanted =
        static_cast<int>(*(static_cast<const unsigned char*>(record) + 8)) -
        0xc0;
    if (wanted != mark) {
        return mark;
    }
    const int total = At<int>(self, 0xb4) + cursor;
    const int span = At<int>(self, 0xb8);
    At<int>(self, 0xc0) = total % span;
    return total / span;
}

// 0x0084ECB0 and 0x0084FC70, byte for byte the same ten bytes: the socket
// handle arrives in eax and goes into both of the places the object keeps it,
// +0x80 and +0x48. Neither has a caller the analysis can see; both are written
// once and registered twice.
void NFS_REGPARM3 StoreSocket_84ecb0(unsigned socket, int /*unused_edx*/,
                                     void* self) {
    At<unsigned>(self, 0x80) = socket;
    At<unsigned>(self, 0x48) = socket;
}

// 0x008505B0. How many whole records stand between the read cursor at +0xCC
// and the write cursor at +0xC8: the difference is brought into the ring by
// the modulus at +0xC4 and then divided by the record stride at +0xC0. Both
// divisions are signed, as the original's idiv is.
int NFS_THISCALL PendingCount_8505b0(void* self) {
    const int span = At<int>(self, 0xc4);
    const int write = At<int>(self, 0xc8);
    const int read = At<int>(self, 0xcc);
    const int used = write >= read ? write - read : span - (read - write);
    return used / At<int>(self, 0xc0);
}

// ------------------------------------------------------------- the states --

// 0x00851160. The third object's version of the same fold, over a state
// machine one step longer: 2 and 3 answer 2, 1 and 5 answer 1, 4 answers 3 and
// anything else answers 4.
int MapState_851160(void* self) {
    const int state = At<int>(self, 0x94);
    if (state == 2 || state == 3) {
        return 2;
    }
    if (state == 1 || state == 5) {
        return 1;
    }
    return state == 4 ? 3 : 4;
}

// ------------------------------------------------------------ the setters --

// 0x00850E60. The third object's version of the same two writes, at +0xF8 and
// +0xF4, taken under the list lock at 0x009C3CD8. The lock is held over both
// writes and the flags word is stored last, which is the order the original
// writes them in.
void SetFieldLocked_850e60(void* self, unsigned value) {
    void* const lock = reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kListLock));
    // The shared SessionLock protocol preserves the original blocking record.
    ::nfs::net::SessionLock::Acquire(lock);
    const unsigned flags = At<unsigned>(self, __builtin_offsetof(DatagramTransportPrefix, pending_f4)) | 2u;
    At<unsigned>(self, __builtin_offsetof(DatagramTransportPrefix, pending_value_f8)) = value;
    At<unsigned>(self, __builtin_offsetof(DatagramTransportPrefix, pending_f4)) = flags;
    ::nfs::net::SessionLock::Release(lock);
}

// 0x0084FC80. Hash the tail of a name from the first '#' in it and put the
// result at +0x98; a name with no '#' leaves the field alone. The hash is the
// five-bit rotate MSVC spells as a shift left, an arithmetic shift right by 27
// and an xor of the two, against the character sign-extended. Every character
// from the '#' to the terminator goes in, the '#' included.
void NFS_REGPARM3 HashTail_84fc80(const char* text, int /*unused_edx*/,
                                  int /*unused_ecx*/, void* self) {
    const char* cursor = ::nfs::str::bytes::Find(text, '#');
    if (cursor == nullptr) {
        return;
    }
    unsigned hash = 0u;
    signed char letter = static_cast<signed char>(*cursor);
    while (letter != 0) {
        hash = (hash << 5) ^ static_cast<unsigned>(static_cast<int>(hash) >> 27) ^
               static_cast<unsigned>(static_cast<int>(letter));
        ++cursor;
        letter = static_cast<signed char>(*cursor);
    }
    At<unsigned>(self, 0x98) = hash;
}

// -------------------------------------------------------- the two objects --

// 0x0084EB20 and 0x0084FAD0, the constructors of the first two transports.
// Both have the same five steps: one block from the game's allocator, the
// whole of it cleared, the row of the object's own function addresses written
// into the head, a critical section opened inside it, and two rings allocated
// whose slot size is the caller's payload rounded up and masked to 0x7FFC.
//
// The addresses written into the head are the original's own literals, this
// constructor's address at +0x00 among them: the game reaches these bodies
// through the slots, and a slot must keep naming the place the game's own code
// names. Where that place is one of ours the E9 in front of it does the rest.
//
// Nothing is undone when either ring fails to allocate; the original does not
// check, and neither does this.

// 0x0084EB20, the transport tagged "TCP". Slot size is the payload plus 0xB,
// the ring at +0xB0 holds `slots` of them and the one at +0xCC holds
// `records`; both counts are kept beside their buffers.
void* Create_84eb20(int payload, int slots, int records) {
    void* const block = ::nfs::memory::AllocateNetworkBlock(0x21cu);
    if (block == nullptr) {
        return nullptr;
    }
    FillDwordsZero(block, 0x87u);

    At<unsigned>(block, 0x00) = CodeAddress(0x0084eb20u);
    At<unsigned>(block, 0x04) = CodeAddress(0x0084e5b0u);
    At<unsigned>(block, 0x08) = CodeAddress(0x0084e650u);
    At<unsigned>(block, 0x0c) = CodeAddress(0x0084e660u);
    At<unsigned>(block, 0x10) = CodeAddress(0x0084e910u);
    At<unsigned>(block, 0x14) = CodeAddress(0x0084e670u);
    At<unsigned>(block, 0x18) = CodeAddress(0x0084ea50u);
    At<unsigned>(block, 0x1c) = CodeAddress(0x0084e6c0u);
    At<unsigned>(block, 0x20) = CodeAddress(0x0084e630u);
    At<unsigned>(block, 0x24) = CodeAddress(0x0084e710u);
    At<unsigned>(block, 0x28) = CodeAddress(0x0084e750u);
    At<unsigned>(block, 0x2c) = CodeAddress(0x0084e760u);
    At<unsigned>(block, 0x30) = CodeAddress(0x0084e860u);
    At<unsigned>(block, 0x34) = CodeAddress(0x0084e8c0u);
    At<unsigned>(block, 0x4c) = 0x00504354u;

    ::nfs::net::SessionLock::Initialize(static_cast<unsigned char*>(block) +
                                       0x1ec);

    const int stride = (payload + 0xb) & 0x7ffc;
    const int first = stride * slots;
    At<int>(block, 0xa0) = stride;
    At<int>(block, 0xa4) = first;
    void* const ring = ::nfs::memory::AllocateNetworkBlock(static_cast<unsigned>(first));

    const int second = stride * records;
    At<int>(block, 0xbc) = stride;
    At<void*>(block, 0xb0) = ring;
    At<int>(block, 0xc0) = second;
    At<void*>(block, 0xcc) =
        ::nfs::memory::AllocateNetworkBlock(static_cast<unsigned>(second));

    At<unsigned>(block, 0x80) = 0;
    At<unsigned>(block, 0x48) = 0;
    At<int>(block, 0x94) = 1;
    At<unsigned>(block, 0x98) = 0;
    return block;
}

// ------------------------------------------------------------- the writes --


// 0x008511B0. Put one payload into the third object's second ring -- stride at
// +0xC0, ring size at +0xC4, write cursor at +0xC8, read cursor at +0xCC, the
// ring itself at +0xD4 -- and answer with how much room is left behind it.
//
// Four answers come out before anything is written, and each is a different
// refusal: -2 when the object is not in state 4, 0 when the ring is full,
// -6 when the payload will not fit a slot, and, for a zero-length payload, the
// count of free slots. That last one is not a refusal at all: the caller asks
// how much room there is by offering nothing, which is why the count is
// answered from the same entry point.
//
// The slot keeps the length at +0x0, the tick at +0x4, a sequence number at
// +0x8 and the ring generation at +0xC, with the payload from +0x10. Which
// sequence the slot gets is what the low bit of the caller's flags decides:
// set, it is the reliable counter at +0xDC, the record goes out immediately
// through 0x0084FD30 and the counter wraps to 0x80 rather than to zero; clear,
// it is the plain counter at +0xD8 and nothing goes out here.
//
// The sweep at the end is a back-pressure valve, not part of the write: when
// fewer than sixteen slots are still free the pending list is walked once and,
// if anything was left standing, retired record by record until 0x008505E0
// stops answering with a positive number. The answer is the free count, or 1
// when that count came out zero.
int Post_8511b0(void* self, const void* payload, int size, int flags) {
    if (At<int>(self, 0x94) != 4) {
        return -2;
    }

    const int stride = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, send_stride_c0));
    const int write = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, send_write_c8));
    const int span = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, send_ring_bytes_c4));
    const int read = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, send_read_cc));
    if ((write + stride) % span == read) {
        return 0;
    }
    if (size > stride - 0x10) {
        return -6;
    }
    if (size == 0) {
        const int used = write >= read ? write - read : span - (read - write);
        return used / stride + 1;
    }

    unsigned char* const slot = At<unsigned char*>(self, __builtin_offsetof(DatagramTransportPrefix, send_ring_d4)) + write;
    *reinterpret_cast<int*>(slot) = size;
    MoveBytes(slot + 0x10, payload, static_cast<unsigned>(size));
    *reinterpret_cast<unsigned*>(slot + 4) = ::nfs::time::TickCount();

    void* const lock = reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kListLock));

    if ((flags & 1) != 0) {
        ::nfs::net::SessionLock::Acquire(lock);
        *reinterpret_cast<int*>(slot + 8) = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, send_reliable_sequence_dc));
        *reinterpret_cast<int*>(slot + 0xc) = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, generation_b0)) - 1;
        static_cast<DatagramTransportPrefix*>(self)->SendRecord(slot);
        const unsigned next = At<unsigned>(self, __builtin_offsetof(DatagramTransportPrefix, send_reliable_sequence_dc)) + 1;
        At<unsigned>(self, __builtin_offsetof(DatagramTransportPrefix, send_reliable_sequence_dc)) = next;
        if (next >= 0x100u) {
            At<unsigned>(self, __builtin_offsetof(DatagramTransportPrefix, send_reliable_sequence_dc)) = 0x80;
        }
        ::nfs::net::SessionLock::Release(lock);
        return 1;
    }

    *reinterpret_cast<int*>(slot + 8) = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, send_sequence_d8));
    At<unsigned>(self, __builtin_offsetof(DatagramTransportPrefix, send_sequence_d8)) = At<unsigned>(self, __builtin_offsetof(DatagramTransportPrefix, send_sequence_d8)) + 1;
    *reinterpret_cast<int*>(slot + 0xc) = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, generation_b0)) - 1;

    const int stepStride = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, send_stride_c0));
    const int stepSpan = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, send_ring_bytes_c4));
    const int moved = (At<int>(self, __builtin_offsetof(DatagramTransportPrefix, send_write_c8)) + stepStride) % stepSpan;
    const int behind = At<int>(self, __builtin_offsetof(DatagramTransportPrefix, send_read_cc));
    At<int>(self, __builtin_offsetof(DatagramTransportPrefix, send_write_c8)) = moved;
    const int free = ((moved - behind + stepSpan) % stepSpan) / stepStride;

    if (free < 0x10) {
        ::nfs::net::SessionLock::Acquire(lock);
        static_cast<DatagramTransportPrefix*>(self)->FlushSendWindow();
        if (Global<int>(NFS_LOCATION_ADDRESS(kPendingFlag)) != 0) {
            const unsigned now = ::nfs::time::TickCount();
            while (::nfs::CodeAt<DropOneFn>(kDropOne)(now) > 0) {
            }
            Global<int>(NFS_LOCATION_ADDRESS(kPendingFlag)) = 0;
        }
        ::nfs::net::SessionLock::Release(lock);
    }

    return free > 0 ? free : 1;
}


}  // namespace nfs::net

NFS_BIND_CODE(0x0084e860, nfs::net::ReadEntry_84e860);
NFS_DIAGNOSTIC_CODE(0x0084e860, nfs::net::ReadEntry_84e860);
NFS_BIND_CODE(0x0084e8c0, nfs::net::ReadEntryThenAdvance_84e8c0);
NFS_DIAGNOSTIC_CODE(0x0084e8c0, nfs::net::ReadEntryThenAdvance_84e8c0);
NFS_BIND_CODE(0x0084eb20, nfs::net::Create_84eb20);
NFS_DIAGNOSTIC_CODE(0x0084eb20, nfs::net::Create_84eb20);
NFS_BIND_CODE(0x0084ecb0, nfs::net::StoreSocket_84ecb0);
NFS_DIAGNOSTIC_CODE(0x0084ecb0, nfs::net::StoreSocket_84ecb0);
NFS_BIND_CODE(0x0084ee40, nfs::net::MatchThenAdvance_84ee40);
NFS_DIAGNOSTIC_CODE(0x0084ee40, nfs::net::MatchThenAdvance_84ee40);
NFS_BIND_CODE(0x0084fc70, nfs::net::StoreSocket_84ecb0);
NFS_DIAGNOSTIC_CODE(0x0084fc70, nfs::net::StoreSocket_84ecb0);
NFS_BIND_CODE(0x0084fc80, nfs::net::HashTail_84fc80);
NFS_DIAGNOSTIC_CODE(0x0084fc80, nfs::net::HashTail_84fc80);
NFS_BIND_CODE(0x008505b0, nfs::net::PendingCount_8505b0);
NFS_DIAGNOSTIC_CODE(0x008505b0, nfs::net::PendingCount_8505b0);
NFS_BIND_CODE(0x00850e60, nfs::net::SetFieldLocked_850e60);
NFS_DIAGNOSTIC_CODE(0x00850e60, nfs::net::SetFieldLocked_850e60);
NFS_BIND_CODE(0x00851160, nfs::net::MapState_851160);
NFS_DIAGNOSTIC_CODE(0x00851160, nfs::net::MapState_851160);
NFS_BIND_CODE(0x00851360, nfs::net::ReadEntry_851360);
NFS_DIAGNOSTIC_CODE(0x00851360, nfs::net::ReadEntry_851360);
NFS_BIND_CODE(0x008513c0, nfs::net::ReadEntryThenAdvance_8513c0);
NFS_DIAGNOSTIC_CODE(0x008513c0, nfs::net::ReadEntryThenAdvance_8513c0);
NFS_BIND_CODE(0x008511b0, nfs::net::Post_8511b0);
NFS_DIAGNOSTIC_CODE(0x008511b0, nfs::net::Post_8511b0);
