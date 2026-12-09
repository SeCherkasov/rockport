#include "game/net/serial/serial_transport.h"
#include "platform/imports.h"
// 0x00858330 -- one packet into the ring of unassigned_27.obj, the same ring
// 0x008575B0 walks (ours since audio/recordrewrite.cpp). Called from
// 0x00858540.
//
// cdecl, three stack arguments, bare `ret` at five exits, answering a count
// or one of two refusals.
//
// The ring is only written while the state word at +0xD0 is 4 or 5; anything
// else is refused with -2. The write cursor at +0xF8 and the span at +0xF0
// give the slot, and a slot that has come round to the mark at +0xFC leaves
// the ring full, answered with nought. A length of nought asks nothing of the
// ring and only answers how much room is left.
//
// A packet is laid at +0x104 plus the cursor: the length first, then the
// bytes sixteen in, in the two runs MSVC expanded a byte count into -- a
// dword run and a byte tail. The three words around it are the sequence
// number at +0x108, which goes up, the countdown at +0xEC, which goes down,
// and GetTickCount. Only then does the cursor move on, under the lock at
// +0x1924, with 0x008575B0 between the two halves of it.
//
// The length is written into the slot before the room for it is checked, and
// the check is against the span plus 0x800 rather than the span alone; both
// are the original's and both are transcribed as they stand.
//
// The answer of the last three exits is the same expression over different
// cursors: how many spans lie between the cursor and the mark, never less
// than one.

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The three imports the original calls through their own slots: the slot
// holds the address, so it is read and called, not called at.
using TickFn = unsigned NFS_STDCALL();
using SectionFn = void NFS_STDCALL(void* section);
constexpr unsigned kTickSlot = 0x008900a4u;
constexpr unsigned kEnterSlot = 0x008901b8u;
constexpr unsigned kLeaveSlot = 0x008901bcu;

// 0x008575B0 -- the ring walk, one register argument. Ours since
// audio/recordrewrite.cpp.
using AdvanceFn = void NFS_REGPARM3(void* ring);

// How many spans lie between the cursor and the mark, never less than one.
int SpansLeft(void* ring, int cursor) {
    const int span = SerialTransport::From(ring).send_capacity;
    const int mark = SerialTransport::From(ring).send_head;
    const int rest = (cursor - mark + span) % span;
    const int answer = rest / SerialTransport::From(ring).send_stride;
    return answer > 0 ? answer : 1;
}

}  // namespace

int SerialTransport::Send(void* ring, const void* source, unsigned length) {
    const int state = SerialTransport::From(ring).state;
    if (state != 4 && state != 5) {
        return -2;
    }

    const int step = SerialTransport::From(ring).send_stride;
    const int cursor = SerialTransport::From(ring).send_tail;
    const int span = SerialTransport::From(ring).send_capacity;
    const int mark = SerialTransport::From(ring).send_head;
    if ((cursor + step) % span == mark) {
        return 0;
    }

    if (length == 0) {
        return ((span - mark + cursor) % span) / step + 1;
    }

    void* const slot =
        static_cast<unsigned char*>(At<void*>(ring, 0x104u)) + cursor;
    At<unsigned>(slot, 0x0u) = length;
    if (length + 4u > static_cast<unsigned>(step) + 0x800u) {
        return -6;
    }

    ::nfs::CopyBlock(Bytes(slot, 0x10u), source, length);
    At<int>(slot, 0x8u) = At<int>(ring, 0x108u);
    At<int>(ring, 0x108u) = At<int>(ring, 0x108u) + 1;
    At<int>(slot, 0xcu) = At<int>(ring, 0xecu) - 1;
    At<unsigned>(slot, 0x4u) = Global<TickFn*>(NFS_IMPORT_AT(GetTickCount))();

    SerialTransport::From(ring).send_tail =
        (SerialTransport::From(ring).send_stride + SerialTransport::From(ring).send_tail) % SerialTransport::From(ring).send_capacity;
    void* const section = Bytes(ring, 0x1924u);
    Global<SectionFn*>(NFS_IMPORT_AT(EnterCriticalSection))(section);
    SerialTransport::AdvanceSendRing(ring);
    Global<SectionFn*>(NFS_IMPORT_AT(LeaveCriticalSection))(section);

    return SpansLeft(ring, SerialTransport::From(ring).send_tail);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00858330, nfs::net::SerialTransport::Send);
NFS_DIAGNOSTIC_CODE(0x00858330, nfs::net::SerialTransport::Send);
