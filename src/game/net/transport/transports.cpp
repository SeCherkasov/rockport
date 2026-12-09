#include "core/original_data/shared/text_tokens.h"
#include "game/net/serial/tapi_session.h"
#include "game/string/formatting/formatter.h"
#include "game/net/transport/broadcast_registry.h"
#include "game/net/sessions/datagram_session_control.h"
#include "game/net/transport/sessiontransportconfigprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void ReleaseSession_84d340(void* session);
void* Create_84eb20(int payload, int slots, int records);
}  // namespace nfs::net



// Batch 15, twentieth file.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

inline void* Ptr(unsigned address) {
    void* place = reinterpret_cast<void*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// The original copies the name byte by byte, terminator included. Written as
// a C loop this is the shape a compiler is free to call `strcpy` for, and no
// C library sits beside the game, so the loop is spelled out.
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

// One of the four transports a session may be holding. The first word is the
// driver, which begins with a block of function pointers of its own rather
// than a vtable -- the original calls them as `push obj; call [obj+K]` and
// lifts the argument itself.
constexpr unsigned kRecords = 0xd8;
constexpr unsigned kRecordSize = 0xc;

using CloseFn = void(void*);
using OpenFn = int(void*, const char*);
using ClockFn = unsigned(void*);
using StateFn = int(void*);

inline void* Held(unsigned char* record) {
    return *reinterpret_cast<void**>(record);
}

template <class Fn>
inline Fn* SlotOf(void* driver, unsigned offset) {
    return *reinterpret_cast<Fn**>(static_cast<unsigned char*>(driver) +
                                   offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0083E650 -- take a session's four transport slots down and stand up the
// ones the flags ask for, then start them against a name.
//
// cdecl, bare `ret`, three stack arguments; every callee is cdecl too.
//
// The flags carry two things at once. The low two bits say which half of the
// job is wanted -- 1 to listen, 2 to reach out, 3 to ask the lobby instead --
// and neither being set is an error. The nibble at 0x0F00 says which of the
// four transports to build, one bit apiece, and an empty nibble is an error as
// well. What is stored back at +0xC4 is the flags with the low two bits struck
// off, so a later round can put its own pair in.
//
// The four slots at +0xD8 are twelve bytes each: the driver, the moment it was
// first seen answering, and the patience it is allowed. All four are closed
// and blanked before anything is built, whatever the flags say.
//
// A kind of 3 does not build transports at all: it hands the name to the lobby
// at +0xA8, making that first if it is not there yet, and answers zero.
//
// Otherwise each set bit of the nibble builds its transport out of the same
// three fields at +0xC8, +0xD0 and +0xCC, and the one at 0x200 is given a
// patience of 5000 when either of the two before it came up, and none when
// they did not. The answer is the last thing a driver said, and the walk stops
// early on the first negative -- the test sits at the head of the turn, so a
// refusal is noticed only on the turn after it.
int OpenTransports_83e650(void* self, unsigned flags, const char* name) {
    const unsigned kind = flags & 3u;
    if (kind == 0) {
        return -1;
    }
    if ((flags & 0xf00u) == 0) {
        return -1;
    }

    auto* const config = static_cast<SessionTransportConfigPrefix*>(self);
    unsigned char* const s = static_cast<unsigned char*>(self);
    CopyText(s + 0x24, name);

    At<unsigned>(s, 0xc4) = flags & ~3u;
    At<unsigned>(s, 0xac) = (flags >> 1) & 1u;

    unsigned char* const records = s + kRecords;
    for (int i = 0; i < 4; ++i) {
        unsigned char* const record = records + i * kRecordSize;
        void* const driver = Held(record);
        if (driver != nullptr) {
            SlotOf<CloseFn>(driver, 4)(driver);
        }
        *reinterpret_cast<void**>(record) = nullptr;
        At<unsigned>(record, 4) = 0;
    }

    if (kind == 3) {
        if (At<void*>(s, 0xa8) == nullptr) {
            using AdoptFn = void(void*);
            auto* const box = BroadcastRegistry::Acquire(8);
            At<void*>(s, 0xa8) = box;
            ::nfs::CodeAt<AdoptFn>(0x0084ca30u)(box);
        }
        using AskFn = void(void*, const char*, const char*, void*, const char*,
                           int);
        ::nfs::CodeAt<AskFn>(0x0084caf0u)(At<void*>(s, 0xa8), Text(NFS_AT(rdata_008C6860)),
                                          name, Ptr(NFS_AT(sharedZeroSentinel)),
                                          Text(NFS_AT(rdata_008C6868)), 0);
        return 0;
    }

    using BuildFn = void*(int, int, int);
    if ((flags & 0x100u) != 0) {
        *reinterpret_cast<void**>(records) =
            ::nfs::CodeAt<BuildFn>(0x00851720u)(config->field_c8,
                                                config->field_d0,
                                                config->field_cc);
        At<unsigned>(s, 0xe0) = 0;
    }
    if ((flags & 0x400u) != 0) {
        At<void*>(s, 0xe4) = DatagramSessionControl::Create(
            config->field_c8, config->field_d0, config->field_cc);
        At<unsigned>(s, 0xec) = 0;
    }
    if ((flags & 0x200u) != 0) {
        At<void*>(s, 0xf0) = ::nfs::Named<BuildFn>(&::nfs::net::Create_84eb20)(
            config->field_c8, config->field_d0, config->field_cc);
        At<unsigned>(s, 0xf8) =
            (Held(records) != nullptr || At<void*>(s, 0xe4) != nullptr) ? 0x1388u
                                                                       : 0u;
    }
    if ((flags & 0x800u) != 0) {
        At<void*>(s, 0xfc) = TapiSession::Create(
            config->field_c8, config->field_d0, config->field_cc);
        At<unsigned>(s, 0x104) = 0;
    }

    int answer = 0;
    for (int i = 0; i < 4; ++i) {
        if (answer < 0) {
            return answer;
        }
        void* const driver = Held(records + i * kRecordSize);
        if (driver == nullptr) {
            continue;
        }
        if ((flags & 2u) != 0) {
            answer = SlotOf<OpenFn>(driver, 0x18)(driver, name);
        } else if ((flags & 1u) != 0) {
            answer = SlotOf<OpenFn>(driver, 0x10)(driver, name);
        }
    }
    return answer;
}

// ---------------------------------------------------------------------------
// 0x0083E860 -- one turn of waiting for a session's transports, and the
// choosing of the one that answered.
//
// cdecl, bare `ret`, one stack argument. The frame cookie at 0x00906980 and
// its check through 0x007D6CB0 are the compiler's and are dropped.
//
// Two things happen here. First, if a lobby is standing and no transport is,
// the lobby is asked where to go; its answer is an address and its out slot a
// second one, and which of the two is larger decides whether the session
// reaches out (the address written into a dotted name with the session's own
// name behind it) or listens (just the name). Either way the round is handed
// back to 0x0083E650 with the stored flags and the missing low bit put in.
//
// Second, the four slots are polled. A driver reporting state 3 has its first
// sighting stamped, and the first one whose patience at +8 has run out since
// that stamp is the winner: its address and ports are copied out to +0xB0
// through +0xC0, every other transport is closed, the lobby and the box beside
// it are let go, and the winner is answered. Nothing having run out answers
// nothing.
//
// The clock is read once, off whichever driver is polled first, and reused --
// a reading of zero is asked again on the next turn, which is what the
// original's `test ebp,ebp` means.
//
// One branch here is dead by construction: after the winner is found the
// original tests the index it just took out of a four step loop and returns
// zero if it were negative. It cannot be, and the test is not reproduced.
void* PickTransport_83e860(void* self) {
    unsigned char* const s = static_cast<unsigned char*>(self);
    unsigned char* const records = s + kRecords;

    if (At<void*>(s, 0xa8) != nullptr) {
        int standing = 0;
        while (standing < 4 &&
               Held(records + standing * kRecordSize) == nullptr) {
            ++standing;
        }
        if (standing == 4) {
            std::uint32_t resolved = 0;
            char text[0x100];

            const std::uint32_t got = BroadcastRegistry::FindValue(
                At<BroadcastRegistry*>(s, 0xa8), Text(NFS_AT(rdata_008C6860)),
                reinterpret_cast<const char*>(s + 0x24), &resolved, 0);

            if (got != 0) {
                using RoundFn = int(void*, unsigned, const char*);
                if (got > resolved) {
                    At<unsigned>(s, 0xb8) = resolved;
                    At<unsigned>(s, 0xb0) = got;
                    ::nfs::str::format::PrintfFormatter::PrintBuffer(
                        text, Text(NFS_AT(rdata_008C6880)), got >> 24, (got >> 16) & 0xffu,
                        (got >> 8) & 0xffu, got & 0xffu, s + 0x24);
                    ::nfs::Named<RoundFn>(&::nfs::net::OpenTransports_83e650)(
                        self, At<unsigned>(s, 0xc4) | 2u, text);
                } else {
                    ::nfs::str::format::PrintfFormatter::PrintBuffer(text, Text(NFS_AT(singleStringFormat)),
                                                        s + 0x24);
                    At<unsigned>(s, 0xb0) = resolved;
                    At<unsigned>(s, 0xb8) = got;
                    ::nfs::Named<RoundFn>(&::nfs::net::OpenTransports_83e650)(
                        self, At<unsigned>(s, 0xc4) | 1u, text);
                }
            }
        }
    }

    unsigned now = 0;
    int stopped = -1;
    for (int i = 0; i < 4; ++i) {
        unsigned char* const record = records + i * kRecordSize;
        void* const driver = Held(record);
        if (driver == nullptr) {
            continue;
        }
        if (now == 0) {
            now = SlotOf<ClockFn>(driver, 0x28)(driver);
        }
        // Re-read: the reading above may have taken the driver away.
        void* const again = Held(record);
        if (SlotOf<StateFn>(again, 0x24)(again) != 3) {
            continue;
        }
        if (At<unsigned>(record, 4) == 0) {
            At<unsigned>(record, 4) = now;
        }
        if (now >= At<unsigned>(record, 8) + At<unsigned>(record, 4)) {
            stopped = i;
            break;
        }
    }

    if (stopped < 0) {
        return nullptr;
    }

    unsigned char* const chosen = records + stopped * kRecordSize;
    At<unsigned>(s, 0xb0) = At<unsigned>(Held(chosen), 0x70);
    At<unsigned>(s, 0xb4) = At<unsigned short>(Held(chosen), 0x78);
    At<unsigned>(s, 0xb8) = At<unsigned>(Held(chosen), 0x74);
    At<unsigned>(s, 0xbc) = At<unsigned short>(Held(chosen), 0x7a);
    At<unsigned>(s, 0xc0) = At<unsigned>(Held(chosen), 0x48);

    for (int i = 0; i < 4; ++i) {
        if (i == stopped) {
            continue;
        }
        unsigned char* const record = records + i * kRecordSize;
        void* const driver = Held(record);
        if (driver == nullptr) {
            continue;
        }
        SlotOf<CloseFn>(driver, 4)(driver);
        *reinterpret_cast<void**>(record) = nullptr;
    }

    using LetGoFn = void(void*);
    if (At<void*>(s, 0xa4) != nullptr) {
        ::nfs::Named<LetGoFn>(&::nfs::net::ReleaseSession_84d340)(At<void*>(s, 0xa4));
        At<void*>(s, 0xa4) = nullptr;
    }
    if (At<void*>(s, 0xa8) != nullptr) {
        ::nfs::Named<LetGoFn>(&::nfs::net::ReleaseSession_84d340)(At<void*>(s, 0xa8));
        At<void*>(s, 0xa8) = nullptr;
    }

    return Held(chosen);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083e650, nfs::net::OpenTransports_83e650);
NFS_DIAGNOSTIC_CODE(0x0083e650, nfs::net::OpenTransports_83e650);
NFS_BIND_CODE(0x0083e860, nfs::net::PickTransport_83e860);
NFS_DIAGNOSTIC_CODE(0x0083e860, nfs::net::PickTransport_83e860);
