#include "game/net/serial/tapi_api.h"
#include "platform/imports.h"
#include "game/net/serial/tapi_session.h"
#include "game/net/serial/serial_transport.h"
#include "game/net/transport/protocol_ascii.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// 0x0084DAB0 -- the modem session's answer to "which line devices do you
// have", written as text into the caller's buffer.
//
// The session is the one src/game/net/serial/edtapicallback.cpp describes: +0x84 the
// number of line devices TAPI reported at initialisation, +0x88 the TAPI
// application handle.
//
// Every device is negotiated up to API 2.0 (0x00010004 low, 0x00020002 high)
// and then asked for its LINEDEVCAPS into a 0x400-byte block whose dwTotalSize
// is set by hand after the block is cleared. A device whose dword at +0x7C
// comes back zero is passed over, and so is one either call refuses.
//
// What happens with the name it got depends on what was asked for:
//
//   * the literal "localhost" -- ten bytes compared with `repz cmpsb`, the
//     terminator included -- collects every device name into the buffer,
//     separated by the caller's own character, which is written before every
//     name but the first;
//   * anything else is compared against each device name with the
//     signed-byte ASCII case-insensitive compare, and the first device that meets
//     it ends the walk: the buffer gets the device's index in decimal through
//     wsprintfA over "%d%c" with a zero for the %c, which is the second
//     terminator the caller expects.
//
// The buffer opens as "*\0\0" -- a star and two terminators -- and ends as two
// terminators after the last name, which is the double-null list the callers
// of 0x0084DCD0 and 0x0084DF40 read.
//
// Refusals: -1 when there is no name or it is empty, -6 when the buffer is
// under 0x40 bytes, when it cannot hold the name and two terminators, or when
// the next device name no longer fits. The answer is 1 otherwise, found or
// not.
//
// cdecl, bare `ret`, five stack arguments. The security cookie is MSVC 7.1's
// /GS check and is not reproduced.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The IAT slot of USER32's wsprintfA, which the original calls through the
// slot itself rather than through a thunk.
using PrintFn = int(char*, const char*, ...);

constexpr auto kLocalHost = NFS_DATA_LOCATION(rdata_008C7050);  // 'localhost'
constexpr auto kIndexForm = NFS_DATA_LOCATION(rdata_008C7048);  // '%d%c'

// The ten bytes of "localhost" and its terminator, compared the way `repz
// cmpsb` compares them: as far as the first difference and no further.
inline bool IsLocalHost(const char* name) {
    const char* wanted = reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kLocalHost));
    for (unsigned i = 0; i < 10; ++i) {
        if (name[i] != wanted[i]) {
            return false;
        }
    }
    return true;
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

}  // namespace

int TapiSession::ListDevices(void* session, const char* name, char* out,
                           int capacity, char separator) {
    char* const start = out;
    out[0] = '*';
    out[1] = '\0';
    out[2] = '\0';

    if (name == nullptr || *name == '\0') {
        return -1;
    }
    if (capacity < 0x40) {
        return -6;
    }
    if (static_cast<unsigned>(capacity) < ::nfs::TextLength(name) + 2) {
        return -6;
    }

    char* cursor = out;
    int room = capacity;

    // The block is the original's one block, reused by every device.
    alignas(8) unsigned char caps[0x400];

    unsigned index = 0;
    if (TapiSession::From(session).device_count != 0) {
        for (;;) {
            unsigned version = 0;
            unsigned char extension[16];
            const unsigned app = TapiSession::From(session).application;
            if (TapiApi::NegotiateVersion(
                    app, index, 0x00010004u, 0x00020002u, &version,
                    extension) == 0) {
                ::nfs::ZeroWordsBlock(caps, 0x100);
                At<unsigned>(caps, 0x0) = 0x400u;
                TapiApi::DeviceCapabilities(
                    TapiSession::From(session).application, index, version, 0, caps);

                if (At<unsigned>(caps, 0x7c) != 0) {
                    const char* const lineName =
                        reinterpret_cast<const char*>(caps) +
                        At<unsigned>(caps, 0x24);

                    if (IsLocalHost(name)) {
                        const unsigned length = ::nfs::TextLength(lineName);
                        if (length + 2 > static_cast<unsigned>(room)) {
                            return -6;
                        }
                        if (cursor != start) {
                            *cursor = separator;
                            ++cursor;
                            --room;
                        }
                        CopyText(cursor, lineName);
                        cursor += ::nfs::TextLength(lineName);
                        room -= static_cast<int>(::nfs::TextLength(lineName));
                    } else if (ProtocolAscii::CompareNoCase(name, lineName) == 0) {
                        Global<PrintFn*>(NFS_IMPORT_AT(wsprintfA))(
                            cursor, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kIndexForm)),
                            index, 0);
                        return 1;
                    }
                }
            }

            ++index;
            if (index >= TapiSession::From(session).device_count) {
                break;
            }
        }
    }

    cursor[0] = '\0';
    cursor[1] = '\0';
    return 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084dab0, nfs::net::TapiSession::ListDevices);
NFS_DIAGNOSTIC_CODE(0x0084dab0, nfs::net::TapiSession::ListDevices);
