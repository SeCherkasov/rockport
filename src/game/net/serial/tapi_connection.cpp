#include "game/net/serial/tapi_session.h"
#include "game/net/serial/tapi_api.h"
#include "game/net/serial/serial_transport.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/fill.h"
#include "game/net/original_data/objects.h"
namespace nfs::net {
// 0x0084D440. TAPI!lineClose on the handle in eax, with -1 answered as
// LINEERR_INVALLINEHANDLE rather than passed on. Nothing arrives on the stack.
int NFS_REGPARM3 TapiSession::CloseLine(unsigned line) {
    if (line == 0xffffffffu) {
        return static_cast<int>(0x8000002bu);
    }
    return TapiApi::Close(line);
}

// 0x0084D460. TAPI!lineGetID for the device class "comm/datamodem": a VARSTRING
// of 0x11C bytes, zeroed and given its own size, and on success the dword that
// follows the six header fields -- the modem's handle. Failure answers -1.
int TapiSession::DeviceId(unsigned line) {
    unsigned buffer[0x47];
    FillWords(buffer, 0u, 0x47u);
    buffer[0] = 0x11cu;
    if (TapiApi::DeviceId(
            line, 0, 0, 1, buffer,
            reinterpret_cast<const char*>(NFS_AT(rdata_008C7030))) != 0) {
        return -1;
    }
    return static_cast<int>(buffer[6]);
}

// 0x0084DCD0. Dial from a session that is sitting in state 2.
//
// A number that does not begin with a digit goes through 0x0084DAB0 first,
// which expands it into sixty-four bytes of frame; a number that does is
// taken as it stands. Either way the leading decimal run is parsed by hand
// into +0x80 -- the comparisons are SIGNED byte compares, so a byte over 0x7F
// ends the run -- the state goes to 4, and 0x0084D590 carries it out.
int TapiSession::Listen(void* session, const char* number) {
    if (TapiSession::From(session).state != 2) {
        return -2;
    }
    char expanded[0x40];
    const char* cursor = number;
    if (static_cast<signed char>(*cursor) < '0' ||
        static_cast<signed char>(*cursor) > '9') {
        TapiSession::ListDevices(session, cursor, expanded, 0x40, 0);
        cursor = expanded;
    }
    TapiSession::From(session).device_index = 0;
    while (static_cast<signed char>(*cursor) >= '0' &&
           static_cast<signed char>(*cursor) <= '9') {
        TapiSession::From(session).device_index =
            TapiSession::From(session).device_index * 10u +
            (static_cast<unsigned>(*cursor) & 0xfu);
        ++cursor;
    }
    TapiSession::From(session).destination[0] = 0;
    TapiSession::From(session).state = 4;
    TapiSession::LineEvent(TapiSession::From(session).device_index, 2, session,
                           0x4000, 0, 0);
    return 0;
}

// 0x0084DDA0. The same dial split at a colon: the decimal run in front becomes
// +0x80 and everything behind the colon is copied into the string at +0x9C.
// The state goes to 3 rather than 4, and a string with no colon in it is
// refused with -3.
int TapiSession::Dial(void* session, const char* number) {
    if (TapiSession::From(session).state != 2) {
        return -2;
    }
    const char* cursor = number;
    TapiSession::From(session).device_index = 0;
    while (static_cast<signed char>(*cursor) >= '0' &&
           static_cast<signed char>(*cursor) <= '9') {
        TapiSession::From(session).device_index =
            TapiSession::From(session).device_index * 10u +
            (static_cast<unsigned>(*cursor) & 0xfu);
        ++cursor;
    }
    const char* const colon = ::nfs::str::bytes::Find(cursor, ':');
    if (colon == nullptr) {
        return -3;
    }
    const char* source = colon + 1;
    char* destination = &TapiSession::From(session).destination[0];
    for (;;) {
        const char one = *source;
        *destination = one;
        ++source;
        ++destination;
        if (one == '\0') {
            break;
        }
    }

    TapiSession::From(session).state = 3;
    TapiSession::LineEvent(TapiSession::From(session).device_index, 2, session,
                           0x4000, 0, 0);
    return 0;
}

// 0x0084DE50. Take a session down. The state word at +0x94 is read TWICE and
// the two tests are not the same set: states 5 and 8 give the port at +0x7C
// back, and states 3, 5 and 8 close the TAPI line at +0x8C. Neither branch
// changes the state directly; the second test observes it again after the call.
int TapiSession::Disconnect(void* session) {
    const int state = TapiSession::From(session).state;
    if (state == 5 || state == 8) {
        SerialTransport::Disconnect(TapiSession::From(session).transport);
    }
    const int again = TapiSession::From(session).state;
    if (again == 3 || again == 5 || again == 8) {
        TapiApi::Close(TapiSession::From(session).line);
    }
    return 0;
}

// 0x0084DEA0. The session's state as the layer above counts it: 3 and 4 are 2,
// 2 and 8 are 1, 6 and 7 are 3, anything unlisted is 4. State 5 is the one the
// session does not answer for itself -- it tails into 0x008582E0 with the port
// at +0x7C in place of its own argument.
int TapiSession::State(void* session) {
    const int state = TapiSession::From(session).state;
    if (state == 3 || state == 4) {
        return 2;
    }
    if (state == 2 || state == 8) {
        return 1;
    }
    if (state == 7 || state == 6) {
        return 3;
    }
    if (state == 5) {
        return SerialTransport::State(TapiSession::From(session).transport);
    }
    return 4;
}

// 0x0084DF10. Sixteen bytes of forwarding: swap the session for the port at
// +0x7C and jump into 0x00858330.
__attribute__((naked)) int TapiSession::ForwardPacket(void*, const void*, unsigned) {
    __asm__ volatile("mov 4(%%esp), %%edx\n\t"
                     "mov 0x7c(%%edx), %%eax\n\t"
                     "mov %%eax, 4(%%esp)\n\t"
                     "jmp %c0" :: "i"(&SerialTransport::Send));
}

__attribute__((naked)) int TapiSession::StopTransport(void*) {
    __asm__ volatile("mov 4(%%esp), %%eax\n\t"
                     "mov 0x7c(%%eax), %%ecx\n\t"
                     "mov %%ecx, 4(%%esp)\n\t"
                     "jmp %c0" :: "i"(&SerialTransport::Stop));
}

__attribute__((naked)) int TapiSession::Peek(void*, void*, int, unsigned*) {
    __asm__ volatile("mov 4(%%esp), %%eax\n\t"
                     "mov 0x7c(%%eax), %%ecx\n\t"
                     "mov %%ecx, 4(%%esp)\n\t"
                     "jmp %c0" :: "i"(&SerialTransport::Peek));
}

__attribute__((naked)) int TapiSession::Receive(void*, void*, int, unsigned*) {
    __asm__ volatile("mov 4(%%esp), %%eax\n\t"
                     "mov 0x7c(%%eax), %%ecx\n\t"
                     "mov %%ecx, 4(%%esp)\n\t"
                     "jmp %c0" :: "i"(&SerialTransport::Receive));
}

} // namespace nfs::net
NFS_BIND_CODE(0x0084d440, nfs::net::TapiSession::CloseLine);
NFS_DIAGNOSTIC_CODE(0x0084d440, nfs::net::TapiSession::CloseLine);
NFS_BIND_CODE(0x0084d460, nfs::net::TapiSession::DeviceId);
NFS_DIAGNOSTIC_CODE(0x0084d460, nfs::net::TapiSession::DeviceId);
NFS_BIND_CODE(0x0084dcd0, nfs::net::TapiSession::Listen);
NFS_DIAGNOSTIC_CODE(0x0084dcd0, nfs::net::TapiSession::Listen);
NFS_BIND_CODE(0x0084dda0, nfs::net::TapiSession::Dial);
NFS_DIAGNOSTIC_CODE(0x0084dda0, nfs::net::TapiSession::Dial);
NFS_BIND_CODE(0x0084de50, nfs::net::TapiSession::Disconnect);
NFS_DIAGNOSTIC_CODE(0x0084de50, nfs::net::TapiSession::Disconnect);
NFS_BIND_CODE(0x0084dea0, nfs::net::TapiSession::State);
NFS_DIAGNOSTIC_CODE(0x0084dea0, nfs::net::TapiSession::State);
NFS_BIND_CODE(0x0084df10, nfs::net::TapiSession::ForwardPacket);
NFS_DIAGNOSTIC_CODE(0x0084df10, nfs::net::TapiSession::ForwardPacket);
NFS_BIND_CODE(0x0084dd90,nfs::net::TapiSession::StopTransport);
NFS_DIAGNOSTIC_CODE(0x0084dd90,nfs::net::TapiSession::StopTransport);
NFS_BIND_CODE(0x0084df20,nfs::net::TapiSession::Peek);
NFS_DIAGNOSTIC_CODE(0x0084df20,nfs::net::TapiSession::Peek);
NFS_BIND_CODE(0x0084df30,nfs::net::TapiSession::Receive);
NFS_DIAGNOSTIC_CODE(0x0084df30,nfs::net::TapiSession::Receive);
