#include "game/net/transport/socketrecordprefix.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/net/sessions/datagram_session_control.h"
#include "game/time/clock.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {
// Native accepts byte-addressed sources, including the caller's char[16].
struct __attribute__((packed, may_alias)) PeerAddressWord {
    unsigned value;
};
static_assert(sizeof(PeerAddressWord) == 4);
static_assert(alignof(PeerAddressWord) == 1);
struct PeerLearningFrame {
    unsigned char bound[16];
    unsigned cookie;
};
static_assert(offsetof(PeerLearningFrame, cookie) == 0x10);
static_assert(sizeof(PeerLearningFrame) == 0x14);
struct __attribute__((packed, may_alias)) DatagramRecordPrefix {
    unsigned stamp;
    unsigned length;
    unsigned char payload[1];
};
static_assert(offsetof(DatagramRecordPrefix, length) == 4);
static_assert(offsetof(DatagramRecordPrefix, payload) == 8);
static_assert(alignof(DatagramRecordPrefix) == 1);
struct ControlSendFrame {
    unsigned unk_00;
    unsigned zero;
    unsigned char byte;
    unsigned char unk_09[3];
    unsigned cookie;
};
static_assert(offsetof(ControlSendFrame, zero) == 4);
static_assert(offsetof(ControlSendFrame, byte) == 8);
static_assert(offsetof(ControlSendFrame, cookie) == 0xc);
static_assert(sizeof(ControlSendFrame) == 0x10);
}

// 0x0084ED50: low control byte, send6, success timing/counters, raw /GS check.
// Native has no EH cleanup. Keep the provider-visible byte's surrounding frame.
void DatagramSessionControl::Send(int code) volatile {
    volatile ControlSendFrame frame;
    frame.cookie = runtime::StackCookie::Capture();
    frame.byte = static_cast<unsigned char>(code);
    void* const channel = connection;
    frame.zero = 0u;
    if (SocketRecordPrefix::SendPacket(
        reinterpret_cast<SocketRecordPrefix*>(channel), const_cast<unsigned char*>(&frame.byte),
                         1, 0, const_cast<unsigned*>(peerAddress), 0x10) == 1) {
        const unsigned now = time::TickCount();
        const unsigned bytes = sentBytes;
        lastSend = now;
        const unsigned packets = sentPackets;
        sentBytes = bytes + 1u;
        sentPackets = packets + 1u;
    }
    runtime::StackCookie::Check(frame.cookie);
}

// 0x0084EDC0: host/port in network order; unsigned elapsed milliseconds.
void DatagramSessionControl::KeepAlive() volatile {
    const auto* peer = reinterpret_cast<const volatile unsigned char*>(peerAddress);
    const unsigned third = peer[6];
    const unsigned fourth = peer[7];
    const unsigned first = peer[4];
    const unsigned second = peer[5];
    const unsigned host = (first << 24) | (second << 16) | (third << 8) | fourth;
    if (host == 0u) return;
    const unsigned port = (static_cast<unsigned>(peer[2]) << 8) | peer[3];
    if (port == 0u) return;
    if (time::TickCount() - lastSend < 1000u) return;
    const int current = state;
    if (current == 1) Send(0x10);
    else if (current == 2) Send(0x11);
}

void DatagramSessionControl::CopyPeer(const void* address) volatile {
    const auto* words = static_cast<const volatile PeerAddressWord*>(address);
    peerAddress[0] = words[0].value;
    peerAddress[1] = words[1].value;
    peerAddress[2] = words[2].value;
    peerAddress[3] = words[3].value;
}

// 0x0084EE80: last-heard publication precedes the packet-byte/state dispatch.
void DatagramSessionControl::Receive(const void* address,
                                      const unsigned char* packet) volatile {
    lastHeard = time::TickCount() - 1000u;
    switch (static_cast<const volatile unsigned char*>(packet)[8]) {
    case 0x10:
        if (state == 2) {
            CopyPeer(address);
            LearnPeer(address);
            state = 3;
        }
        Send(0x12);
        return;
    case 0x11:
        if (state == 1) CopyPeer(address);
        return;
    case 0x12:
        if (state == 1) {
            LearnPeer(address);
            state = 3;
        }
        return;
    case 0x14:
        if (state == 3) state = 4;
        return;
    default:
        return;
    }
}

// 0x0084EC30: peer byte order, bind4, local0, raw normal-path cookie check.
void DatagramSessionControl::LearnPeer(const void* address) volatile {
    volatile PeerLearningFrame frame;
    frame.cookie = runtime::StackCookie::Capture();
    const auto* peer = static_cast<const volatile unsigned char*>(address);
    const unsigned first = peer[4];
    const unsigned third = peer[6];
    const unsigned second = peer[5];
    const unsigned fourth = peer[7];
    peerHost = (first << 24) | (second << 16) | (third << 8) | fourth;
    const unsigned highPort = peer[2];
    const unsigned lowPort = peer[3];
    void* const channel = connection;
    peerPort = static_cast<unsigned short>((highPort << 8) | lowPort);
    SocketRecordPrefix::Query(static_cast<SocketRecordPrefix*>(channel), 0x62696e64u,
                          const_cast<unsigned char*>(frame.bound), 0x10);
    const unsigned local = IPv4SocketAddress::LocalInterfaceHost();
    const unsigned boundLow = frame.bound[3];
    const unsigned boundHigh = frame.bound[2];
    localHost = local;
    localPort = static_cast<unsigned short>((boundHigh << 8) | boundLow);
    runtime::StackCookie::Check(frame.cookie);
}

// 0x0084ECC0: ring positions before Tick, immediate next idle send allowed.
void DatagramSessionControl::ResetTimers() volatile {
    sendHead = 0u;
    sendTail = 0u;
    receiveHead = 0u;
    receiveTail = 0u;
    lastSend = time::TickCount() - 5000u;
    unk_dc = -1;
}

// 0x0084ED00: record length wraps as an x86 word, then goes to send6 as int.
int DatagramSessionControl::SendRecord(const void* record) volatile {
    void* const channel = connection;
    const auto* entry = static_cast<const volatile DatagramRecordPrefix*>(record);
    const unsigned lengthWord = entry->length + 1u;
    const int length = static_cast<int>(lengthWord);
    if (SocketRecordPrefix::SendPacket(
        reinterpret_cast<SocketRecordPrefix*>(channel),
                         const_cast<unsigned char*>(entry->payload), length, 0,
                         const_cast<unsigned*>(peerAddress), 0x10) != length) {
        return -1;
    }
    const unsigned now = time::TickCount();
    const unsigned bytes = sentBytes;
    lastSend = now;
    const unsigned packets = sentPackets;
    sentPackets = packets + 1u;
    sentBytes = bytes + lengthWord;
    return length;
}

// 0x0084F0A0: unsigned absolute deadline comparison, including its wrap.
void DatagramSessionControl::Idle() volatile {
    if (state != 3) return;
    const unsigned head = sendHead;
    const unsigned tail = sendTail;
    if (head != tail) return;
    const unsigned now = time::TickCount();
    if (now > lastSend + 5000u) Send(0x13);
}

// 0x0084F290: the physical caller consumes the full zero EAX result.
int DatagramSessionControl::SayGoodbye() volatile {
    if (state == 3) {
        Send(0x14);
        unk_98 = 0u;
        state = 4;
    }
    return 0;
}
}  // namespace nfs::net
