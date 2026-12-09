#include "game/net/serial/tapi_api.h"
#include "platform/imports.h"
#include "game/net/serial/tapi_session.h"
#include "game/net/serial/serial_transport.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// 0x00857050 -- the frame reader of the serial transport whose constructor
// stands in serialtransport.cpp and whose teardown stands in
// sessionserialport.cpp. Its only caller is the port's pump at 0x00857810,
// which reaches it with a direct `call` at 0x0085791B and the transport in
// ebx: MSVC handed the object over outside the convention, so the entry point
// here is the NFS_TAKE_EBX_CDECL_R thunk of src/core/preserve.h and the body
// takes it as its first parameter. `ret` at 0x008572B7 is bare and the caller
// drops the one word it pushed -- cdecl over a single pointer.
//
// The link carries framed packets: 'G', 'S', a length byte, the complement of
// that byte, then `length + 8` bytes of body, a sixteen-bit sum of those bytes
// stored low byte first, and CRLF. Sixteen bytes of overhead, and the sum is
// the walk `sum = sum * 13 + byte`: the original keeps it in ax and reads it
// back with `movzx edx,ax` at 0x008570EB, so whatever the multiply carries
// above the sixteenth bit never reaches the comparison. The same instruction
// explains the garbage the original tolerates in the upper half of edx at
// 0x008570D0 -- `movzx dx,BYTE PTR [ecx]` leaves the counter's high word
// there, and it can only reach bits the answer discards.
//
// Everything else is the bookkeeping of a stream that arrives in pieces. The
// buffer sits at +0x10C of the transport and holds what the last read left;
// +0x90C counts it, and 0x800 is its capacity. A frame that is recognised but
// not yet whole asks for more; a header failing its own complement, its CRLF
// or its sum has its 'G' overwritten so the next scan walks past it; and a
// scan that finds the next candidate moves what it found back to the head of
// the buffer before the parse starts over. The parse therefore always runs
// with the cursor at the head, which is why the original's two frame slots
// [esp+0x10] and [esp+0x14] hold the same address at every read of them.
//
// Reads go through the overlapped ReadFile at +0x84 and, when that answers
// ERROR_IO_PENDING, through GetOverlappedResult. A read that brings nothing
// waits on the port's event at +0xA8 and arms WaitCommEvent with the second
// OVERLAPPED at +0x98 -- the original clears the first one there all the same,
// at 0x0085720E, and that is written out as it stands. All six are imports, so
// they are called through their slots and not by address.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class Signature>
inline Signature* ImportAt(unsigned slot) {
    Signature* entry;
    __builtin_memcpy(&entry, reinterpret_cast<const void*>(slot), sizeof entry);
    return entry;
}

using ReadFileFn = int NFS_STDCALL(void* file, void* buffer, unsigned count,
                                   unsigned* read, void* overlapped);
using LastErrorFn = unsigned NFS_STDCALL();
using OverlappedFn = int NFS_STDCALL(void* file, void* overlapped,
                                     unsigned* read, int wait);
using WaitFn = unsigned NFS_STDCALL(void* handle, unsigned timeout);
using CommEventFn = int NFS_STDCALL(void* file, unsigned* mask,
                                    void* overlapped);
using TickCountFn = unsigned NFS_STDCALL();

constexpr unsigned kReadFile = 0x00890250u;
constexpr unsigned kGetLastError = 0x00890188u;
constexpr unsigned kGetOverlappedResult = 0x00890138u;
constexpr unsigned kWaitForSingleObject = 0x008902d0u;
constexpr unsigned kWaitCommEvent = 0x0089013cu;
constexpr unsigned kGetTickCount = 0x008900a4u;

constexpr unsigned kPort = 0x80u;
constexpr unsigned kReadOverlapped = 0x84u;
constexpr unsigned kEventOverlapped = 0x98u;
constexpr unsigned kEvent = 0xa8u;
constexpr unsigned kReadCount = 0xc0u;
constexpr unsigned kEventMask = 0xc4u;
constexpr unsigned kBuffer = 0x10cu;
constexpr unsigned kHeld = 0x90cu;

constexpr unsigned kCapacity = 0x800u;
constexpr unsigned kIoPending = 0x3e5u;
constexpr unsigned kWaitTimeout = 0x102u;

constexpr unsigned kFrameLength = 0x0u;
constexpr unsigned kFrameTime = 0x4u;
constexpr unsigned kFrameBody = 0x8u;

// The four words of the read's OVERLAPPED, cleared before every read and
// again before the port event is armed.
inline void ClearOverlapped(void* transport) {
    At<unsigned>(transport, kReadOverlapped) = 0;
    At<unsigned>(transport, kReadOverlapped + 4u) = 0;
    At<unsigned>(transport, kReadOverlapped + 8u) = 0;
    At<unsigned>(transport, kReadOverlapped + 12u) = 0;
}

}  // namespace

int SerialTransport::ReadFrameIncoming(void* transport, void* const volatile* frameCell) {
    unsigned char* const base = Bytes(transport, kBuffer);
    unsigned* const readCount = &At<unsigned>(transport, kReadCount);
    void* const port = At<void*>(transport, kPort);
    int held = At<int>(transport, kHeld);
    int more = 0;

    for (;;) {
        if (more == 0 && held >= 8) {
            if (base[0] == 'G' && base[1] == 'S' &&
                base[2] == static_cast<unsigned char>(~base[3])) {
                const unsigned count = static_cast<unsigned>(base[2]) + 8u;
                if (held < static_cast<int>(count + 8u)) {
                    more = 1;
                    continue;
                }
                if (base[count + 6u] == '\r' && base[count + 7u] == '\n') {
                    unsigned sum = 0;
                    for (unsigned i = 0; i < count; ++i) {
                        sum = sum * 13u + base[4u + i];
                    }
                    const unsigned given =
                        static_cast<unsigned>(base[count + 4u]) |
                        (static_cast<unsigned>(base[count + 5u]) << 8);
                    if ((sum & 0xffffu) == given) {
                        void* const frame = *frameCell;
                        ::nfs::CopyBlock(Bytes(frame, kFrameBody), base + 4,
                                         count);
                        At<unsigned>(frame, kFrameLength) = count - 8u;
                        const unsigned now = ImportAt<TickCountFn>(NFS_IMPORT_AT(GetTickCount))();
                        At<unsigned>(*frameCell, kFrameTime) = now;

                        const int left =
                            held - static_cast<int>(count) - 8;
                        At<int>(transport, kHeld) = left;
                        if (left != 0) {
                            ::nfs::CopyBlock(base, base + count + 8u,
                                             static_cast<unsigned>(left));
                        }
                        return 1;
                    }
                }
                // A header that does not hold up: strike its 'G' out so the
                // scan below walks past it, and start the parse over.
                base[0] = 0;
                continue;
            }

            // Walk to the next candidate header and bring it to the head.
            unsigned char* scan = base + 1;
            --held;
            if (held > 0) {
                for (;;) {
                    if (scan[0] == 'G' &&
                        (held <= 1 || scan[1] == 'S') &&
                        (held <= 3 ||
                         scan[2] == static_cast<unsigned char>(~scan[3]))) {
                        break;
                    }
                    ++scan;
                    --held;
                    if (held <= 0) {
                        break;
                    }
                }
                if (held > 0) {
                    ::nfs::CopyBlock(base, scan,
                                     static_cast<unsigned>(held));
                }
            }
            continue;
        }

        ClearOverlapped(transport);
        const int done = ImportAt<ReadFileFn>(NFS_IMPORT_AT(ReadFile))(
            port, base + held, kCapacity - static_cast<unsigned>(held),
            readCount, Bytes(transport, kReadOverlapped));
        if (done == 0 &&
            ImportAt<LastErrorFn>(NFS_IMPORT_AT(GetLastError))() == kIoPending) {
            ImportAt<OverlappedFn>(NFS_IMPORT_AT(GetOverlappedResult))(
                port, Bytes(transport, kReadOverlapped), readCount, 1);
        }

        if (*readCount != 0) {
            held += static_cast<int>(*readCount);
            more = 0;
            continue;
        }

        if (ImportAt<WaitFn>(NFS_IMPORT_AT(WaitForSingleObject))(
                At<void*>(transport, kEvent), 0) == kWaitTimeout) {
            At<int>(transport, kHeld) = held;
            return 0;
        }

        ClearOverlapped(transport);
        if (ImportAt<CommEventFn>(NFS_IMPORT_AT(WaitCommEvent))(
                port, &At<unsigned>(transport, kEventMask),
                Bytes(transport, kEventOverlapped)) == 0 &&
            ImportAt<LastErrorFn>(NFS_IMPORT_AT(GetLastError))() == kIoPending) {
            At<int>(transport, kHeld) = held;
            return 0;
        }
        more = 1;
    }
}

int SerialTransport::ReadFrame(void* transport, void* frame) {
    return ReadFrameIncoming(transport, &frame);
}

NFS_TAKES_EBX_CDECL __attribute__((naked)) int SerialTransport::ReadFrameEntry(void*) {
    __asm__ volatile("lea 4(%%esp), %%edx\n\tpush %%edx\n\tpush %%ebx\n\t"
                     "call %c0\n\tlea 8(%%esp), %%esp\n\tret"
                     :: "i"(&SerialTransport::ReadFrameIncoming));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00857050, nfs::net::SerialTransport::ReadFrameEntry);
NFS_DIAGNOSTIC_CODE(0x00857050, nfs::net::SerialTransport::ReadFrameEntry);
