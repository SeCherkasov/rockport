#include "core/hook.h"
#include "game/net/transport/network_word_order.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// Batch 15, thirty-fourth file.

// The two-register shape this file needs is NFS_PASS_EAX_ESI_CDECL_R in
// src/core/preserve.h, and 0x0083EDB0 is the address it was written for:
// eventsendpacket.cpp reaches the same one the same way.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using ReadFn = int(void*, void*, int, unsigned*);
using AskFn = unsigned(void*);
using CloseFn = void(void*);

// The driver here is not an object with a vtable: the original reads the table
// pointer and hands that very pointer to the slot behind it --
// `mov eax,DWORD PTR [esi]; push eax; call DWORD PTR [eax+0x34]` at 0x0083EF42,
// and the same shape at 0x0083EF6D and 0x0083F188. So the slot sits at
// `driver + offset` and not one dereference deeper; written the other way the
// call went through `[[driver]+offset]`. Nothing caught it because the check
// that reads conventions looks at `OriginalAt<...>(address)`, and a slot has no
// address; nothing crashed because this code only runs with a packet on the
// wire.
template <class Fn>
inline Fn* Slot(void* driver, unsigned offset) {
    return reinterpret_cast<Fn*>(At<void*>(driver, offset));
}

}  // namespace

NFS_PASS_EAX_ESI_CDECL_R(int, SendNote, (void*, void*), 0x0083edb0u)

// ---------------------------------------------------------------------------
// 0x0083EF10 -- take one packet off the wire and account for it.
//
// The connection arrives in eax and nothing at all on the stack, so the
// declaration is regparm: the first slot of that is eax, and the rest of the
// convention costs nothing when there is only one argument. The answer is 1
// when a packet was taken and 0 when there was none to take or the driver
// answered with nonsense.
//
// The ring at +0x194 is written by the driver and read here, +0x198 saying how
// far the reading has got and +0x19C how far the writing has. A packet is only
// looked at when there is a whole one there -- 0x21B bytes -- and it is read
// into the space eight bytes into it, at most 0x210 of them.
//
// The last byte of what came in is the packet's own kind and moves to +6. A
// kind with 0x40 set carries twelve more bytes behind it: the moment the far
// end sent, the moment it last heard from us, and a word of its own. Those are
// what the round trip is worked out from, and the trip is only believed when it
// is between zero and 2500 -- anything else is a clock that moved.
//
// The trip goes two places. One is the running pair at +0x1C and +0x20, mean
// and spread, each dragged toward the new figure by however long it has been
// since the last packet -- a whole step at a quarter of a second and none at
// all beyond it. The other is the ring of thirty-two summaries at +0x84, eight
// bytes each: least, most, mean and count. A quarter of a second starts a new
// one; anything sooner widens the one that stands.
int NFS_REGPARM3 Drain_83ef10(void* self) {
    const int read = At<int>(self, 0x198);
    if (At<int>(self, 0x19c) - read < 0x21b) {
        return 0;
    }

    unsigned char* const packet =
        static_cast<unsigned char*>(At<void*>(self, 0x194)) + read;

    unsigned arrived = 0;
    void* driver = At<void*>(self, 0);
    const int count = Slot<ReadFn>(driver, 0x34)(driver, packet + 8, 0x210,
                                                 &arrived);
    if (count <= 0 || count > 0x20f) {
        return 0;
    }
    At<unsigned short>(packet, 4) = static_cast<unsigned short>(count);

    driver = At<void*>(self, 0);
    const unsigned now = Slot<AskFn>(driver, 0x28)(driver);
    At<unsigned>(self, 0x24) = now;
    ++At<int>(self, 0x28);
    At<unsigned>(self, 0x44) = now;
    At<unsigned>(self, 0x3c) += At<unsigned short>(packet, 4);

    if (At<unsigned>(self, 0x4c) != 0 &&
        now - At<unsigned>(self, 0x4c) > 0x64u) {
        At<unsigned>(self, 0x4c) = 0;
        At<unsigned>(self, 0x54) = now;
    }
    if (At<unsigned>(self, 0x54) != 0 &&
        now - At<unsigned>(self, 0x54) > 0x64u) {
        At<unsigned>(self, 0x54) = 0;
        At<unsigned>(self, 0x4c) = now;
    }

    --At<unsigned short>(packet, 4);
    unsigned length = At<unsigned short>(packet, 4);
    const unsigned char kind = packet[8 + length];
    packet[6] = kind;

    if ((kind & 0x40) != 0) {
        length = static_cast<unsigned short>(length - 12u);
        At<unsigned short>(packet, 4) = static_cast<unsigned short>(length);
        unsigned char* const trailer = packet + 8 + length;
        const unsigned sent = At<unsigned>(trailer, 0);
        const unsigned heard = At<unsigned>(trailer, 4);
        const unsigned tail = At<unsigned>(trailer, 8);
        packet[6] = static_cast<unsigned char>(packet[6] ^ 0x40);

        int elapsed = static_cast<int>(arrived) -
                      static_cast<int>(At<unsigned>(self, 0xc));
        if (elapsed < 10) {
            elapsed = 10;
        }
        At<unsigned>(self, 0xc) = arrived;
        At<unsigned>(self, 0x10) =
            NetworkWordOrder::Reverse32(heard);
        At<unsigned>(self, 0x30) =
            NetworkWordOrder::Reverse16(static_cast<unsigned short>(tail));

        // The subtraction is done in sixteen bits by the original and the
        // answer read back as a signed word, so the wrap is part of it.
        const unsigned short mine =
            static_cast<unsigned short>(At<unsigned>(self, 0xc));
        const unsigned short theirs = static_cast<unsigned short>(
            NetworkWordOrder::Reverse32(sent));
        const short trip = static_cast<short>(mine - theirs);

        if (trip >= 0 && trip <= 0x9c4) {
            const int measured = trip;

            if (elapsed >= 0x400) {
                At<int>(self, 0x1c) = measured;
                At<int>(self, 0x20) = 0;
            } else {
                const int rest = 0x400 - elapsed;
                int spread = measured - At<int>(self, 0x1c);
                if (spread < 0) {
                    spread = -spread;
                }
                At<int>(self, 0x20) =
                    (At<int>(self, 0x20) * rest + spread * elapsed) / 1024;
                At<int>(self, 0x1c) =
                    (At<int>(self, 0x1c) * rest + measured * elapsed) / 1024;
            }
            At<int>(self, 0x2c) = At<int>(self, 0x1c) + At<int>(self, 0x20);

            if (arrived - At<unsigned>(self, 0x18) >= 0xfau) {
                At<unsigned>(self, 0x18) = arrived;
                const int slot = (At<int>(self, 0x80) + 1) & 0x1f;
                At<int>(self, 0x80) = slot;
                unsigned short* const summary = &At<unsigned short>(
                    self, 0x84u + static_cast<unsigned>(slot) * 8u);
                summary[0] = static_cast<unsigned short>(trip);
                summary[1] = static_cast<unsigned short>(trip);
                summary[2] = static_cast<unsigned short>(trip);
                summary[3] = 1;
            } else {
                const int slot = At<int>(self, 0x80);
                unsigned short* const summary = &At<unsigned short>(
                    self, 0x84u + static_cast<unsigned>(slot) * 8u);
                if (measured < static_cast<int>(summary[0])) {
                    summary[0] = static_cast<unsigned short>(trip);
                }
                if (measured > static_cast<int>(summary[1])) {
                    summary[1] = static_cast<unsigned short>(trip);
                }
                const int held = static_cast<int>(summary[3]);
                const int total =
                    static_cast<int>(summary[2]) * held + measured;
                summary[3] = static_cast<unsigned short>(held + 1);
                summary[2] = static_cast<unsigned short>(total / (held + 1));
            }
            At<unsigned>(self, 0x7c) = arrived;
        }
    }

    const unsigned char what = packet[6];
    if (what == 1) {
        const unsigned short left = At<unsigned short>(packet, 8);
        if (static_cast<short>(left) > 0) {
            At<unsigned short>(packet, 8) =
                static_cast<unsigned short>(left - 1);
            SendNote(packet, self);
        }
        return 1;
    }
    if (what == 3) {
        void* const owner = At<void*>(self, 0);
        Slot<CloseFn>(owner, 0x1c)(owner);
        return 1;
    }
    if (what != 0) {
        const unsigned step = (At<unsigned short>(packet, 4) + 0xbu) & 0x7ffcu;
        At<unsigned>(packet, 0) = step;
        At<int>(self, 0x198) += static_cast<int>(step);
    }
    return 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083ef10, nfs::net::Drain_83ef10);
NFS_DIAGNOSTIC_CODE(0x0083ef10, nfs::net::Drain_83ef10);
