#include "game/net/serial/tapi_api.h"
#include "platform/imports.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/serial/tapi_session.h"
#include "game/net/serial/serial_transport.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Opening and closing the serial port of the serial transport (the
// handshake around it is in audio/serialstate.cpp, the transport object in
// net/serialtransport.cpp). The port handle is at +0x80 of the
// transport, the state word at +0xD0.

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

// 0x00856FE0 clears the port's counters in esi (its only argument; it never
// writes esi), nothing on the stack, bare `ret`; its eax is not read.

// KERNEL32 imports, called through their IAT slots.
using Handle857da0Fn = int NFS_STDCALL(unsigned handle);
using Value857da0Fn = int NFS_STDCALL(unsigned handle, unsigned value);
using Block857da0Fn = int NFS_STDCALL(unsigned handle, void* block);
using Setup857da0Fn = int NFS_STDCALL(unsigned handle, unsigned in,
                                      unsigned out);
using GetConfig857da0Fn = int NFS_STDCALL(unsigned handle, void* config,
                                          unsigned* size);
using SetConfig857da0Fn = int NFS_STDCALL(unsigned handle, void* config,
                                          unsigned size);
using Create857da0Fn = unsigned NFS_STDCALL(const char* name,
                                            unsigned access, unsigned share,
                                            void* security,
                                            unsigned disposition,
                                            unsigned flags, void* pattern);

constexpr unsigned kSetCommMask = 0x00890134u;
constexpr unsigned kPurgeComm = 0x0089012cu;
constexpr unsigned kCloseHandle = 0x00890078u;
constexpr unsigned kSetupComm = 0x00890114u;
constexpr unsigned kSetCommTimeouts = 0x00890118u;
constexpr unsigned kGetCommConfig = 0x0089011cu;
constexpr unsigned kSetCommConfig = 0x00890120u;
constexpr unsigned kGetCommState = 0x00890124u;
constexpr unsigned kSetCommState = 0x00890128u;
constexpr unsigned kSetEvent = 0x00890198u;
constexpr unsigned kCreateFileA = 0x008902acu;

}  // namespace

// 0x00857DA0, 984 bytes. Opens the serial port named "PORT[:options]" or
// "TAPI..." for the transport; with no name and state 4 it closes the port
// instead (state 5, SetCommMask 2, PurgeComm 0xF, CloseHandle, handle -1)
// and answers 0. Otherwise the state must be 1 (then 0x00856FE0 resets the
// port first) or 5, else the answer is -8. A name that does not start with
// "TAPI" is opened with CreateFileA (-4 when that fails) and configured by
// GetCommState/SetCommState: binary, DTR on, no DSR, ByteSize 8, one stop
// bit, EvtChar '\n', and the comma-separated options +RTS/-RTS/+CTS/-CTS
// and a decimal baud rate. A "TAPI" name takes the decimal number at the
// start of the copied name (always 0 after "TAPI", as the original reads
// it) as the handle and, when that is not zero, is configured through
// GetCommConfig/SetCommConfig instead. Both paths set the queues (0x2000,
// 0x1000), the timeouts (-1, 0, 0, 0, 0), purge 0xC, signal the three
// events at +0x94, +0xA8, +0xBC and move to state 4 (from 5) or 5, and
// answer 0. Cdecl, bare `ret`, two stack words; the /GS cookie is checked
// on every exit.
int SerialTransport::Open(void* self, const char* name) {
    const unsigned cookie = runtime::StackCookie::Capture();
    unsigned timeouts[5];
    timeouts[0] = 0xffffffffu;
    timeouts[1] = 0;
    timeouts[2] = 0;
    timeouts[3] = 0;
    timeouts[4] = 0;

    // 0x00857DE5..0x00857E44: close.
    if (name == nullptr && SerialTransport::From(self).state == 4) {
        SerialTransport::From(self).state = 5;
        Global<Value857da0Fn*>(NFS_IMPORT_AT(SetCommMask))(At<unsigned>(self, 0x80), 2);
        Global<Value857da0Fn*>(NFS_IMPORT_AT(PurgeComm))(At<unsigned>(self, 0x80), 0xf);
        Global<Handle857da0Fn*>(NFS_IMPORT_AT(CloseHandle))(At<unsigned>(self, 0x80));
        At<unsigned>(self, 0x80) = 0xffffffffu;
        runtime::StackCookie::Check(cookie);
        return 0;
    }

    // 0x00857E45..0x00857E75: only from state 1 or 5.
    const int state = SerialTransport::From(self).state;
    if (state == 1) {
        SerialTransport::Reset(self);
    } else if (state != 5) {
        runtime::StackCookie::Check(cookie);
        return -8;
    }

    // 0x00857E7A..0x00857EB9: the port name up to ':' and the options
    // after it.
    char port[0x20];
    ::nfs::str::bytes::CopyPadded(port, name, 0x20);
    const char* options;
    if (::nfs::str::bytes::Find(port, 0x3a) != nullptr) {
        char* const colon =
            ::nfs::str::bytes::Find(port, 0x3a);
        *colon = 0;
        options = ::nfs::str::bytes::Find(name, 0x3a) + 1;
    } else {
        options = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }

    // 0x00857EBE..0x00857FB9: the handle.
    unsigned line = 0;
    if (::nfs::str::bytes::ComparePrefix(
            port, reinterpret_cast<const char*>(NFS_AT(rdata_008C705C)), 4) == 0) {
        const signed char* digit =
            reinterpret_cast<const signed char*>(port);
        signed char c = *digit;
        if (c >= 0x30) {
            while (c <= 0x39) {
                line = line * 10 + (static_cast<unsigned>(c) & 0xfu);
                ++digit;
                c = *digit;
                if (c < 0x30) {
                    break;
                }
            }
        }
        At<unsigned>(self, 0x80) = line;
    } else {
        const unsigned handle = Global<Create857da0Fn*>(NFS_IMPORT_AT(CreateFileA))(
            port, 0xc0000000u, 0, nullptr, 3, 0x40000080u, nullptr);
        At<unsigned>(self, 0x80) = handle;
        if (handle == 0xffffffffu) {
            runtime::StackCookie::Check(cookie);
            return -4;
        }
    }

    // 0x00857F03..0x00857F35: queues, timeouts, event mask.
    Global<Setup857da0Fn*>(NFS_IMPORT_AT(SetupComm))(At<unsigned>(self, 0x80), 0x2000,
                                       0x1000);
    Global<Block857da0Fn*>(NFS_IMPORT_AT(SetCommTimeouts))(At<unsigned>(self, 0x80),
                                             timeouts);
    Global<Value857da0Fn*>(NFS_IMPORT_AT(SetCommMask))(At<unsigned>(self, 0x80), 2);

    if (line != 0) {
        // 0x00857F43..0x00857F8E: through the COMMCONFIG (its DCB at +8).
        unsigned char config[0x1000];
        unsigned size = 0x1000;
        Global<GetConfig857da0Fn*>(NFS_IMPORT_AT(GetCommConfig))(At<unsigned>(self, 0x80),
                                                   config, &size);
        At<unsigned>(config, 0x10) =
            (At<unsigned>(config, 0x10) | 1u) & 0xffffb4ffu;
        At<unsigned char>(config, 0x21) = 0xa;
        Global<SetConfig857da0Fn*>(NFS_IMPORT_AT(SetCommConfig))(At<unsigned>(self, 0x80),
                                                   config, size);
    } else {
        // 0x00857FDA..0x00858113: through the DCB and the options.
        unsigned char dcb[0x1c];
        At<unsigned>(dcb, 0x0) = 0x1c;
        Global<Block857da0Fn*>(NFS_IMPORT_AT(GetCommState))(At<unsigned>(self, 0x80), dcb);
        unsigned flags =
            ((((At<unsigned>(dcb, 0x8) | 1u) & 0xffffb4ffu) | 2u) &
             0xffffff97u) |
            0x10u;
        At<unsigned char>(dcb, 0x19) = 0xa;
        At<unsigned char>(dcb, 0x12) = 8;
        At<unsigned char>(dcb, 0x14) = 0;
        At<unsigned>(dcb, 0x8) = flags;
        if (options != nullptr) {
            while (*options != 0) {
                if (*options == 0x2c) {
                    ++options;
                }
                if (::nfs::str::bytes::ComparePrefix(options,
                            reinterpret_cast<const char*>(NFS_AT(rdata_008C7694)),
                            4) == 0) {
                    At<unsigned>(dcb, 0x8) =
                        (At<unsigned>(dcb, 0x8) & 0xffffefffu) | 0x2000u;
                }
                if (::nfs::str::bytes::ComparePrefix(options,
                            reinterpret_cast<const char*>(NFS_AT(rdata_008C768C)),
                            4) == 0) {
                    At<unsigned>(dcb, 0x8) =
                        (At<unsigned>(dcb, 0x8) & 0xffffdfffu) | 0x1000u;
                }
                if (::nfs::str::bytes::ComparePrefix(options,
                            reinterpret_cast<const char*>(NFS_AT(rdata_008C7684)),
                            4) == 0) {
                    At<unsigned>(dcb, 0x8) |= 4u;
                }
                if (::nfs::str::bytes::ComparePrefix(options,
                            reinterpret_cast<const char*>(NFS_AT(rdata_008C767C)),
                            4) == 0) {
                    At<unsigned>(dcb, 0x8) &= 0xfffffffbu;
                }
                // 0x008580B5..0x008580E6: a decimal baud rate, stored at
                // every digit.
                signed char c = static_cast<signed char>(*options);
                if (c >= 0x30 && c <= 0x39) {
                    unsigned baud = 0;
                    At<unsigned>(dcb, 0x4) = 0;
                    c = static_cast<signed char>(*options);
                    while (c >= 0x30 && c <= 0x39) {
                        baud = baud * 10 + (static_cast<unsigned>(c) & 0xfu);
                        ++options;
                        At<unsigned>(dcb, 0x4) = baud;
                        c = static_cast<signed char>(*options);
                    }
                }
                // 0x008580E8..0x00858102: skip to the next comma.
                c = static_cast<signed char>(*options);
                while (c != 0x2c && c != 0) {
                    ++options;
                    c = static_cast<signed char>(*options);
                }
            }
        }
        Global<Block857da0Fn*>(NFS_IMPORT_AT(SetCommState))(At<unsigned>(self, 0x80), dcb);
    }

    // 0x00858119..0x00858177: purge, signal, next state.
    Global<Value857da0Fn*>(NFS_IMPORT_AT(PurgeComm))(At<unsigned>(self, 0x80), 0xc);
    Handle857da0Fn* const signal = Global<Handle857da0Fn*>(NFS_IMPORT_AT(SetEvent));
    signal(At<unsigned>(self, 0x94));
    signal(At<unsigned>(self, 0xa8));
    signal(At<unsigned>(self, 0xbc));
    SerialTransport::From(self).state = (SerialTransport::From(self).state != 5 ? 1 : 0) + 4;
    runtime::StackCookie::Check(cookie);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00857da0, nfs::net::SerialTransport::Open);
NFS_DIAGNOSTIC_CODE(0x00857da0, nfs::net::SerialTransport::Open);
