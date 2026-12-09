#include "game/net/transport/ipv4_socket_address.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/sessions/datagram_session_control.h"
#include "core/fill.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::time {
unsigned TickCount();
}
namespace nfs::net {
namespace {
struct __attribute__((packed, may_alias)) ReceiveRecord {
    unsigned stamp;
    unsigned length;
    unsigned char code;
    unsigned char payload[1];
};
struct __attribute__((packed, may_alias)) OutputStamp {
    unsigned value;
};
static_assert(alignof(ReceiveRecord) == 1);
static_assert(offsetof(ReceiveRecord, payload) == 9);
static_assert(alignof(OutputStamp) == 1);
struct __attribute__((packed, may_alias)) AddressHalf {
    unsigned short value;
};
static_assert(alignof(AddressHalf) == 1);
struct OpenFrame {
    unsigned peerPort;
    unsigned host;
    unsigned char address[16];
    unsigned cookie;
};
static_assert(offsetof(OpenFrame, address) == 8);
static_assert(offsetof(OpenFrame, cookie) == 24);
static_assert(sizeof(OpenFrame) == 28);
typedef unsigned ArgumentWord __attribute__((may_alias));
}

// 0x0084F4E0: the callback is published before notification bit1.
void* DatagramSessionControl::SetNotify(NotifyCallback* callback) volatile {
    notifyCallback = callback;
    pending = pending | 2u;
    return const_cast<DatagramSessionControl*>(this);
}

// 0x0084F520/550: close only a held channel; state0 is unconditional.
int DatagramSessionControl::Disconnect() volatile {
    void* const channel = connection;
    if (channel != nullptr) {
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(channel));
        connection = nullptr;
        socketMirror = nullptr;
    }
    state = 0;
    return 0;
}

// 0x0084F580: hold one state observation for all branches.
int DatagramSessionControl::State() const volatile {
    const int current = state;
    if (current == 1 || current == 2) return 2;
    if (current == 0 || current == 4) return 1;
    return current == 3 ? 3 : 4;
}

// 0x0084F6D0: hold length across a forward copy; read stamp after that copy.
int DatagramSessionControl::Peek(void* destination, int limit, const void* tagCell) volatile {
    const unsigned tail = receiveTail;
    if (tail == receiveHead) return -7;
    auto* const record = reinterpret_cast<const volatile ReceiveRecord*>(
        reinterpret_cast<unsigned>(receiveRecords) + tail);
    const int length = static_cast<int>(record->length - 1u);
    const int count = length >= limit ? limit : length;
    CopyBlock(destination, const_cast<const unsigned char*>(record->payload),
               static_cast<unsigned>(count));
    const unsigned tag = static_cast<const volatile OutputStamp*>(tagCell)->value;
    if (tag != 0u) reinterpret_cast<volatile OutputStamp*>(tag)->value = record->stamp;
    return length;
}

// 0x0084F730: the cursor reads are fresh after Peek and its aliased output.
int DatagramSessionControl::Read(void* destination, int limit, void* tag) volatile {
    // Native Read passes its own copied argument cell to the inner Peek.
    volatile unsigned copiedTag = reinterpret_cast<unsigned>(tag);
    const int taken = Peek(destination, limit, const_cast<const unsigned*>(&copiedTag));
    if (taken >= 0) {
        const unsigned tail = receiveTail;
        const int stride = receiveStride;
        receiveTail = static_cast<unsigned>(static_cast<int>(
            static_cast<unsigned>(stride) + tail) % receiveRingBytes);
    }
    return taken;
}

// 0x0084F780: passive bind, arm first, then optional peer and state2.
int DatagramSessionControl::OpenPassive(const char* text, void* portCell) volatile {
    volatile OpenFrame frame;
    frame.cookie = runtime::StackCookie::Capture();
    const auto finish = [&frame](int result) {
        runtime::StackCookie::Check(frame.cookie);
        return result;
    };
    if (state != 0 || connection != nullptr) return finish(-2);
    // The parser writes the physical caller's original session argument word.
    volatile auto& port = *static_cast<volatile ArgumentWord*>(portCell);
    auto* const address = const_cast<unsigned char*>(frame.address);
    // Native WORD family/port and three DWORD zero stores before parsing.
    reinterpret_cast<volatile AddressHalf*>(address)->value = 2u;
    reinterpret_cast<volatile AddressHalf*>(address + 2)->value = 0u;
    reinterpret_cast<volatile OutputStamp*>(address + 4)->value = 0u;
    reinterpret_cast<volatile OutputStamp*>(address + 8)->value = 0u;
    reinterpret_cast<volatile OutputStamp*>(address + 12)->value = 0u;
    const int parsed = IPv4SocketAddress::ParseFields(
        const_cast<unsigned*>(&frame.host), const_cast<unsigned*>(&port),
        const_cast<unsigned*>(&frame.peerPort), text);
    if ((parsed & 2) == 0) return finish(-3);
    const unsigned boundPort = port;
    frame.address[2] = static_cast<unsigned char>(boundPort >> 8);
    frame.address[3] = static_cast<unsigned char>(boundPort);
    ResetTimers();
    const int handle = reinterpret_cast<int>(SocketRecordPrefix::Open(2, 2, 0));
    connection = reinterpret_cast<void*>(handle);
    socketMirror = reinterpret_cast<void*>(handle);
    if (handle == 0) return finish(-4);
    if (SocketRecordPrefix::BindLocal(reinterpret_cast<SocketRecordPrefix*>(handle), address, 16) < 0) {
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(connection));
        connection = nullptr;
        socketMirror = nullptr;
        return finish(-5);
    }
    SocketRecordPrefix::ConfigureNotifications(
        static_cast<SocketRecordPrefix*>(connection), 2u, 100u,
        const_cast<DatagramSessionControl*>(this),
        reinterpret_cast<NfsCodePtr>(&PumpIfFree_84f3c0));
    const unsigned host = frame.host;
    if (host != 0u) {
        unsigned wanted = frame.peerPort;
        if (wanted == 0u) wanted = port + 1u;
        auto* const peer = reinterpret_cast<volatile unsigned char*>(peerAddress);
        peerAddress[1] = 0u;
        peer[7] = static_cast<unsigned char>(host);
        peer[6] = static_cast<unsigned char>(host >> 8);
        peer[5] = static_cast<unsigned char>(host >> 16);
        reinterpret_cast<volatile AddressHalf*>(peer + 2)->value = 0u;
        reinterpret_cast<volatile AddressHalf*>(peer)->value = 2u;
        peerAddress[2] = 0u;
        peerAddress[3] = 0u;
        peer[4] = static_cast<unsigned char>(host >> 24);
        peer[2] = static_cast<unsigned char>(wanted >> 8);
        peer[3] = static_cast<unsigned char>(wanted);
    }
    state = 2;
    return finish(0);
}

// 0x0084F930: active bind failure leaves its socket held, as in native.
int DatagramSessionControl::OpenActive(const char* text, void* portCell) volatile {
    volatile OpenFrame frame;
    frame.cookie = runtime::StackCookie::Capture();
    const auto finish = [&frame](int result) {
        runtime::StackCookie::Check(frame.cookie);
        return result;
    };
    if (state != 0 || connection != nullptr) return finish(-2);
    // The parser writes the physical caller's original session argument word.
    volatile auto& port = *static_cast<volatile ArgumentWord*>(portCell);
    const int parsed = IPv4SocketAddress::ParseFields(
        const_cast<unsigned*>(&frame.host), const_cast<unsigned*>(&port),
        const_cast<unsigned*>(&frame.peerPort), text);
    if ((parsed & 3) != 3) return finish(-3);
    if (frame.peerPort == 0u) {
        const unsigned bound = port;
        frame.peerPort = bound;
        port = bound + 1u;
    }
    ResetTimers();
    const int handle = reinterpret_cast<int>(SocketRecordPrefix::Open(2, 2, 0));
    connection = reinterpret_cast<void*>(handle);
    socketMirror = reinterpret_cast<void*>(handle);
    if (handle == 0) return finish(-4);
    auto* const address = const_cast<unsigned char*>(frame.address);
    const unsigned bound = port;
    reinterpret_cast<volatile AddressHalf*>(address + 2)->value = 0u;
    frame.address[3] = static_cast<unsigned char>(bound);
    reinterpret_cast<volatile AddressHalf*>(address)->value = 2u;
    reinterpret_cast<volatile OutputStamp*>(address + 4)->value = 0u;
    reinterpret_cast<volatile OutputStamp*>(address + 8)->value = 0u;
    reinterpret_cast<volatile OutputStamp*>(address + 12)->value = 0u;
    frame.address[2] = static_cast<unsigned char>(bound >> 8);
    if (SocketRecordPrefix::BindLocal(reinterpret_cast<SocketRecordPrefix*>(handle), address, 16) < 0) return finish(-5);
    const unsigned host = frame.host;
    auto* const peer = reinterpret_cast<volatile unsigned char*>(peerAddress);
    peerAddress[1] = 0u;
    peer[7] = static_cast<unsigned char>(host);
    peer[6] = static_cast<unsigned char>(host >> 8);
    peer[5] = static_cast<unsigned char>(host >> 16);
    peer[4] = static_cast<unsigned char>(host >> 24);
    const unsigned wanted = frame.peerPort;
    reinterpret_cast<volatile AddressHalf*>(peer + 2)->value = 0u;
    peer[3] = static_cast<unsigned char>(wanted);
    void* const channel = connection;
    reinterpret_cast<volatile AddressHalf*>(peer)->value = 2u;
    peerAddress[2] = 0u;
    peerAddress[3] = 0u;
    peer[2] = static_cast<unsigned char>(wanted >> 8);
    SocketRecordPrefix::ConfigureNotifications(
        static_cast<SocketRecordPrefix*>(channel), 2u, 100u,
        const_cast<DatagramSessionControl*>(this),
        reinterpret_cast<NfsCodePtr>(&PumpIfFree_84f3c0));
    state = 1;
    return finish(0);
}
}  // namespace nfs::net
