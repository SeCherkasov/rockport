#include "game/net/serial/tapi_api.h"
#include "platform/imports.h"
#include "game/net/serial/tapi_session.h"
#include "game/net/serial/serial_transport.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// 0x0084D590 -- the TAPI callback of the modem session, and the one place the
// session's state word at +0x94 is driven from outside.
//
// It is a lineCallbackFunc: TAPI hands it (hDevice, dwMessage, dwInstance,
// dwParam1, dwParam2, dwParam3), and `ret 0x18` says the callee takes the six
// words off, so NFS_STDCALL. It answers nothing -- neither 0x0084DD7F nor
// 0x0084DE3F reads eax after the call, and the epilogue at 0x0084D96B leaves
// whatever was there. Listen and Dial also invoke it directly to drive the
// session by hand.
//
// Only LINE_CALLSTATE (dwMessage == 2) is looked at, and inside it only three
// call states: LINECALLSTATE_OFFERING (2), LINECALLSTATE_CONNECTED (0x100) and
// LINECALLSTATE_DISCONNECTED (0x4000).
//
// The session, which arrives as dwInstance: +0x7C the serial port object the
// layer above owns, +0x80 the device index the dialled number was parsed into,
// +0x88 the TAPI application handle, +0x8C the line handle (-1 when there is
// none), +0x90 the call handle, +0x94 the state word, +0x98 the last request
// id or error, +0x9C the text after the colon of a "device:name" dial.
//
// The states are the ones TapiSession::State reads at 0x0084DEA0: 2 idle,
// 3 dialling with a name, 4 dialling without one, 5 connected, 6 and 7 hanging
// up in each of those two flavours, 8 failed.
//
// OFFERING is answered when the session is waiting for a call (4) or hanging
// up one it placed without a name (7); the hDevice of the message is the call
// handle and is kept. A refused answer stops there. CONNECTED, and an answer
// that succeeded, both go on to name the modem: "TAPI%d:" over the id
// 0x0084D460 reads out of the line, handed to the port object -- through
// 0x00858270 from state 3, 0x00858180 from state 4 and 0x00857DA0 from 6 and
// 7 -- and the session settles in state 5. A line with no id is closed and the
// session fails.
//
// DISCONNECTED is the long half. From state 4 the line is closed and reopened
// for monitoring; from state 3 it is reopened for ownership and the call is
// placed again over the name at +0x9C. From state 5 the port is told the line
// is going down and the same reopen follows -- for monitoring when there is no
// name, for ownership and a fresh call when there is. Every reopen or replace
// that refuses leaves the session in state 8.
//
// The security cookie
// (0x00906980 into the slot under the 0x100 byte text buffer, checked through
// 0x007D6CB0 before each of the seven returns) is MSVC 7.1's /GS check and is
// not reproduced -- see the note in src/game/net/legacy/paramtext.cpp.


namespace nfs::net {
namespace {

// The image's own sprintf, called through the same IAT slot the original calls
// it through. Only "TAPI%d:" at 0x008C7040 ever goes through it here.
using SprintfFn = int(char*, const char*, ...);
constexpr unsigned kSprintfSlot = 0x00890374u;
constexpr auto kTapiNameFormat = NFS_DATA_LOCATION(rdata_008C7040);

// The line goes away and the session with it. The DISCONNECTED arms close
// without looking; this one, which the naming path uses, does not close a
// handle that is already -1.
void FailSession(void* session) {
    const unsigned line = TapiSession::From(session).line;
    if (line != 0xffffffffu) {
        TapiApi::Close(line);
    }
    TapiSession::From(session).line = 0xffffffffu;
    TapiSession::From(session).state = 8;
}

// Close the line and reopen it, the four-line preamble every DISCONNECTED arm
// shares. `privileges` is 4 for monitoring and 1 for ownership.
int ReopenLine(void* session, int privileges) {
    TapiApi::Close(TapiSession::From(session).line);
    TapiSession::From(session).line = 0xffffffffu;
    return TapiSession::OpenLine(TapiSession::From(session).device_index, TapiSession::From(session).application,
                                &TapiSession::From(session).line, session, privileges, 0x10);
}

// Reopen for ownership and place the call again. The request id -- or the
// error -- is kept at +0x98 either way; anything that is not positive closes
// the line and fails the session.
bool ReopenAndCall(void* session) {
    if (ReopenLine(session, 1) != 0) {
        TapiSession::From(session).state = 8;
        return false;
    }
    const int placed =
        TapiSession::PlaceCall(&TapiSession::From(session).destination[0], TapiSession::From(session).line,
                               &TapiSession::From(session).call, 0);
    TapiSession::From(session).request_result = placed;
    if (placed > 0) {
        return true;
    }
    TapiApi::Close(TapiSession::From(session).line);
    TapiSession::From(session).line = 0xffffffffu;
    TapiSession::From(session).state = 8;
    return false;
}

// "TAPI%d:" over the id of the modem behind the line. A line with no id is the
// end of the session; otherwise the name goes to `post` and the session
// settles in state five.
using PortPoster = int(void*, const char*);
void NameThePort(void* session, PortPoster* poster) {
    const int identifier = TapiSession::DeviceId(TapiSession::From(session).line);
    if (identifier == -1) {
        FailSession(session);
        return;
    }
    char name[0x100];
    (*reinterpret_cast<SprintfFn**>(NFS_IMPORT_AT(wsprintfA)))(
        name, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kTapiNameFormat)), identifier);
    poster(TapiSession::From(session).transport, name);
    TapiSession::From(session).state = 5;
}

}  // namespace

// ----------------------------------------------------------------- modem --

void NFS_STDCALL TapiSession::LineEvent(unsigned device, unsigned message,
                                  void* instance, unsigned state,
                                  unsigned /*param2*/, unsigned /*param3*/) {
    if (message != 2u) {  // LINE_CALLSTATE
        return;
    }

    void* const session = instance;

    if (state == 0x4000u) {  // LINECALLSTATE_DISCONNECTED
        if (TapiSession::From(session).state == 4) {
            ReopenLine(session, 4);
            return;
        }
        if (TapiSession::From(session).state == 3 && !ReopenAndCall(session)) {
            return;
        }

        // Hanging up from the connected state. The two arms differ only in
        // whether there is a name to dial back with, and the original asks the
        // port for its state once for each of them -- twice on the way to the
        // second, which is why both tests are written out.
        if (TapiSession::From(session).state == 5 &&
            SerialTransport::State(
                TapiSession::From(session).transport) == 3 &&
            TapiSession::From(session).destination[0] == '\0') {
            TapiSession::From(session).state = 7;
            SerialTransport::Open(TapiSession::From(session).transport,
                                                   nullptr);
            if (ReopenLine(session, 4) != 0) {
                TapiSession::From(session).state = 8;
            }
            return;
        }
        if (TapiSession::From(session).state != 5) {
            return;
        }
        if (SerialTransport::State(
                TapiSession::From(session).transport) != 3) {
            return;
        }
        if (TapiSession::From(session).destination[0] == '\0') {
            return;
        }
        TapiSession::From(session).state = 6;
        SerialTransport::Open(TapiSession::From(session).transport,
                                               nullptr);
        ReopenAndCall(session);
        return;
    }

    if (state == 2u) {  // LINECALLSTATE_OFFERING
        const int waiting = TapiSession::From(session).state;
        if (waiting != 4 && waiting != 7) {
            return;
        }
        TapiSession::From(session).call = device;
        const int answered =
            TapiApi::Answer(device, nullptr, 0);
        TapiSession::From(session).request_result = answered;
        if (answered != 0) {
            return;
        }
    } else if (state != 0x100u) {  // LINECALLSTATE_CONNECTED
        return;
    }

    const int settled = TapiSession::From(session).state;
    if (settled == 4 || settled == 3) {
        // The state selects the original listen/connect transition.
        NameThePort(session,
                    TapiSession::From(session).state == 3 ? &SerialTransport::Connect
                                                : &SerialTransport::Listen);
        return;
    }
    if (settled == 7 || settled == 6) {
        NameThePort(session, &SerialTransport::Open);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084d590, nfs::net::TapiSession::LineEvent);
NFS_DIAGNOSTIC_CODE(0x0084d590, nfs::net::TapiSession::LineEvent);
