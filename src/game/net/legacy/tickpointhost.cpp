#include "game/net/transport/protocol_ascii.h"
#include "game/time/clock.h"
#include "game/net/transport/address_lookup_record.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/http/http_fetch.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_REGPARM3 Drain_83ef10(void* self);
}  // namespace nfs::net
namespace nfs::time {
}  // namespace nfs::time



// Batch 15, twenty-eighth file.
//
// Two more of the socket layer. The first hands two registers at once to a
// helper -- NFS_PASS_EAX_ESI_CDECL_R in src/core/preserve.h -- and the second
// is itself entered with two, which is NFS_TAKE_ESI_EAX_CDECL_R there. Both
// were written out by hand here when this batch was written and moved into the
// header afterwards; the register arguments come first in the body's list, esi
// then eax, as the name says.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline void CopyText(void* to, const void* from) {
    void* d = to;
    const void* s = from;
    unsigned char c;
    __asm__ volatile(
        "1: movb (%1),%2\n\t"
        "movb %2,(%0)\n\t"
        "incl %1\n\t"
        "incl %0\n\t"
        "testb %2,%2\n\t"
        "jne 1b"
        : "+r"(d), "+r"(s), "=&q"(c)
        :
        : "memory", "cc");
}

inline unsigned TextLength(const char* text) {
    const char* walk = text;
    while (*walk != 0) {
        ++walk;
    }
    return static_cast<unsigned>(walk - text);
}

// The record 0x0083EDB0 is handed: a place at +0, a count at +4, flags at +6
// and one more word at +8. The original fills in only the count and the flags
// and leaves the rest of its frame as it found it, so nothing else is written
// here either.
//
// The record is not twelve bytes. With bit 0x40 of the flags 0x0083EDB0 adds
// a twelve-byte trailer at +8+count and a flag byte after it (0x0083EE3D,
// 0x0083EE69), so it writes up to +0x15. The original's record is the whole
// 0x20C bytes between [esp+0xC] and the cookie at [esp+0x218] of Tick's
// frame; a twelve-byte one would put that trailer over our own frame.
struct Note {
    unsigned where;
    unsigned short size;
    unsigned char kind;
    unsigned char spare;
    unsigned char payload[0x204];
};
static_assert(sizeof(Note) == 0x20c, "the record 0x0083EDB0 writes into");


}  // namespace

NFS_PASS_EAX_ESI_CDECL_R(int, SendNote, (const void*, void*), 0x0083edb0u)

// ---------------------------------------------------------------------------
// 0x0083F200 -- one turn of the connection's own clock.
//
// The object comes in ecx and nothing on the stack, and neither of the two
// callers looks at eax afterwards, so the answer is nothing.
//
// The turn is three things one after another. First the reader is drained: it
// is called again and again while it keeps answering that it moved something,
// with +0x1D4 standing up as a guard against being entered twice and +0x1D0
// counting the rounds.
//
// Then, once a second, three rates are worked out -- bytes in, bytes out, and
// the wire cost of the packets, forty-one bytes of header each -- all as
// thousandths over the true interval rather than over the second that was
// asked for. The counters they are made of go back to zero and the two
// snapshots are taken again.
//
// Last are the four timers at +0x40..+0x54, which are two pairs: one of each
// pair holds the moment something was asked for, the other the moment it was
// answered, and a hundred ticks without an answer moves the mark to the other
// half of the pair. And after half a second of silence altogether, an empty
// packet goes out to say the line is still there -- but only when the driver
// reports fewer than eight of something and more than none.
void NFS_THISCALL Tick_83f200(void* self) {
    using DrainFn = int NFS_REGPARM3(void*);
    using AskFn = int(void*);
    using CountFn = int(void*, int, int, int);

    while (At<int>(self, 0x1d4) <= 0) {
        At<int>(self, 0x1d4) = 1;
        const int moved = ::nfs::Named<DrainFn>(&::nfs::net::Drain_83ef10)(self);
        At<int>(self, 0x1d4) = 0;
        if (moved <= 0) {
            break;
        }
        ++At<int>(self, 0x1d0);
    }

    void* const driver = At<void*>(self, 0);
    At<int>(self, 0x1c4) = 0;
    const unsigned now = static_cast<unsigned>(
        (*reinterpret_cast<AskFn**>(static_cast<unsigned char*>(driver) +
                                    0x28))(driver));

    At<unsigned>(self, 0x24) = now;
    ++At<unsigned>(self, 0x28);

    const unsigned elapsed = now - At<unsigned>(self, 0x64);
    if (elapsed >= 0x3e8u) {
        void* const table = At<void*>(self, 0);

        At<unsigned>(self, 0x58) = At<unsigned>(self, 0x184) * 0x3e8u / elapsed;
        At<unsigned>(self, 0x184) = 0;

        At<unsigned>(self, 0x5c) = At<unsigned>(self, 0x188) * 0x3e8u / elapsed;
        At<unsigned>(self, 0x188) = 0;

        const unsigned packets =
            At<unsigned>(table, 0x64) - At<unsigned>(self, 0x190);
        const unsigned wire = (packets * 0x29u - At<unsigned>(self, 0x18c) +
                               At<unsigned>(table, 0x5c)) *
                              0x3e8u;
        At<unsigned>(self, 0x60) = wire / elapsed;

        At<unsigned>(self, 0x18c) = At<unsigned>(table, 0x5c);
        At<unsigned>(self, 0x190) = At<unsigned>(table, 0x64);
        At<unsigned>(self, 0x64) = now;
    }

    if (At<unsigned>(self, 0x48) != 0 &&
        now - At<unsigned>(self, 0x48) > 0x64u) {
        At<unsigned>(self, 0x48) = 0;
        At<unsigned>(self, 0x50) = now;
    }
    if (At<unsigned>(self, 0x50) != 0 &&
        now - At<unsigned>(self, 0x50) > 0x64u &&
        now - At<unsigned>(self, 0x40) < 0x32u) {
        At<unsigned>(self, 0x50) = 0;
        At<unsigned>(self, 0x48) = now;
    }
    if (At<unsigned>(self, 0x4c) != 0 &&
        now - At<unsigned>(self, 0x4c) > 0x64u) {
        At<unsigned>(self, 0x4c) = 0;
        At<unsigned>(self, 0x54) = now;
    }
    if (At<unsigned>(self, 0x54) != 0 &&
        now - At<unsigned>(self, 0x54) > 0x64u &&
        now - At<unsigned>(self, 0x44) < 0x32u) {
        At<unsigned>(self, 0x54) = 0;
        At<unsigned>(self, 0x4c) = now;
    }

    if (now - At<unsigned>(self, 8) > 0x1f4u) {
        void* const table = At<void*>(self, 0);
        const int outstanding =
            (*reinterpret_cast<CountFn**>(static_cast<unsigned char*>(table) +
                                          0x2c))(table, 0, 0, 0);
        if (outstanding > 0 && outstanding < 8) {
            Note empty;
            empty.size = 0;
            empty.kind = 0x40;
            SendNote(&empty, self);
        }
    }
}

namespace {

// ---------------------------------------------------------------------------
// 0x008638A0 -- point one connection at a host and start it going again.
//
// The object arrives in esi, the host name in eax, and the address and the port
// on the stack. The answer is a number: -1 when the name will not fit in the
// 0x100 bytes the record keeps for it, -2 when the address is longer than the
// room at +0x134 says, and zero once the connection stands.
//
// The old socket is dropped whenever the name or the port has changed -- and
// also whenever the state is anything but 7, unless 7 with nothing pending at
// +0x124, which is the one case that keeps a socket already good.
//
// Whether a fresh socket is made at all is decided a second time after the
// name has been written down, and by the same question: a state of 7 whose name
// and port still match steps straight to 3, and everything else copies the name
// in, opens a socket with 0x0084B650 and steps to 1.
int PointAtHostBody(void* self, const char* name, const char* address,
                    int port) {
    using MarkFn = int (void*, int);
    using DropFn = int (void*);
    // 0x00863260 opens on `mov esi,ecx` and ends on a bare `ret`, so it is
    // thiscall with no stack argument and an answer in eax. Written
    // NFS_REGPARM3 it worked by accident -- that convention hands the
    // third argument over in ecx as well -- but it zeroed eax and edx for
    // nothing and threw the answer away. audio/advancefillslot.cpp says
    // the same address the right way round.
    using WakeFn = char* NFS_THISCALL(void*);

    if (TextLength(address) >= 0x100u) {
        return -1;
    }
    if (TextLength(name) + 1u > At<unsigned>(self, 0x134)) {
        return -2;
    }

    char* const kept = static_cast<char*>(self) + 0xc;

    bool stale = ::nfs::net::ProtocolAscii::CompareNoCase(address, kept) != 0 ||
                 port != At<int>(self, 0x110);
    if (stale) {
        void* const socket = At<void*>(self, 0);
        if (socket != nullptr) {
            SocketRecordPrefix::ShutdownDirections(reinterpret_cast<SocketRecordPrefix*>(socket), 2);
            SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(At<void*>(self, 0)));
        }
        At<void*>(self, 0) = nullptr;
        At<int>(self, 0x114) = 0;
    }

    const bool holding = At<int>(self, 0x114) == 7 &&
                         At<int>(self, 0x124) == 0 &&
                         At<void*>(self, 0) != nullptr;
    if (!holding) {
        void* const socket = At<void*>(self, 0);
        if (socket != nullptr) {
            SocketRecordPrefix::ShutdownDirections(reinterpret_cast<SocketRecordPrefix*>(socket), 2);
            SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(At<void*>(self, 0)));
        }
        At<void*>(self, 0) = nullptr;
        At<int>(self, 0x114) = 0;
    }

    CopyText(At<void*>(self, 0x130), name);
    At<int>(self, 0x144) = 3;
    At<unsigned>(self, 0x14c) =
        ::nfs::time::TickCount() + At<unsigned>(self, 0x148);
    At<int>(self, 0x150) = 0;

    bool reused = false;
    if (At<int>(self, 0x114) == 7 &&
        ::nfs::net::ProtocolAscii::CompareNoCase(address, kept) == 0 &&
        port == At<int>(self, 0x110)) {
        At<int>(self, 0x114) = 3;
        reused = true;
    }

    if (!reused) {
        CopyText(kept, address);
        At<int>(self, 0x110) = port;
        // Native863A05 publishes lookup+4 before the +10C/+114 transitions.
        *reinterpret_cast<void* volatile*>(static_cast<unsigned char*>(self) + 4) =
            AddressLookupRecord::Create(kept, 0x1e);
        *reinterpret_cast<volatile int*>(static_cast<unsigned char*>(self) + 0x10c) = 0;
        *reinterpret_cast<volatile int*>(static_cast<unsigned char*>(self) + 0x114) = 1;
    }

    *reinterpret_cast<volatile int*>(static_cast<unsigned char*>(self) + 0x11c) = 0;
    static_cast<void>(::nfs::net::HttpFetch::Pump(self));
    return 0;
}

}  // namespace

NFS_TAKE_ESI_EAX_CDECL_R(2, int, PointAtHost_8638a0,
                            (const char*, int), PointAtHostBody)

}  // namespace nfs::net

NFS_BIND_CODE(0x0083f200, nfs::net::Tick_83f200);
NFS_DIAGNOSTIC_CODE(0x0083f200, nfs::net::Tick_83f200);
NFS_BIND_CODE(0x008638a0, nfs::net::PointAtHost_8638a0);
NFS_DIAGNOSTIC_CODE(0x008638a0, nfs::net::PointAtHost_8638a0);
