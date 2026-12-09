#include "game/memory/allocation/heap.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/session_lock.h"
#include "game/net/sessions/datagram_session_control.h"
#include "core/fill.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::time {
unsigned TickCount();
}
namespace nfs::net {
namespace {
struct __attribute__((packed, may_alias)) RingRecord {
    unsigned stamp;
    unsigned length;
    unsigned char code;
    unsigned char payload[1];
};
static_assert(offsetof(RingRecord, length) == 4);
static_assert(offsetof(RingRecord, code) == 8);
static_assert(offsetof(RingRecord, payload) == 9);
static_assert(alignof(RingRecord) == 1);
struct ReceiveFrame {
    int length;
    unsigned char sender[16];
    unsigned cookie;
};
static_assert(offsetof(ReceiveFrame, sender) == 4);
static_assert(offsetof(ReceiveFrame, cookie) == 20);
static_assert(sizeof(ReceiveFrame) == 24);
}

// 0x0084F5D0: signed IDIV ring arithmetic, forward copy, two sequence lanes.
int DatagramSessionControl::Queue(const void* data, int length,
                                   unsigned flags) volatile {
    if (state != 3) return -2;
    const int stride = sendStride;
    const unsigned head = sendHead;
    const int size = sendRingBytes;
    const int next = static_cast<int>(head + static_cast<unsigned>(stride)) % size;
    const unsigned tail = sendTail;
    if (next == static_cast<int>(tail)) return 0;
    if (length > static_cast<int>(static_cast<unsigned>(stride) - 11u)) return -6;
    if (length == 0) {
        const int used = static_cast<int>(static_cast<unsigned>(size) - tail + head) % size;
        return static_cast<int>(static_cast<unsigned>(used / stride) + 1u);
    }
    auto* const record = reinterpret_cast<RingRecord*>(
        reinterpret_cast<unsigned>(sendRecords) + head);
    auto* const observed = static_cast<volatile RingRecord*>(record);
    observed->length = static_cast<unsigned>(length);
    CopyBlock(record->payload, data, static_cast<unsigned>(length));
    if ((flags & 1u) != 0u) {
        const unsigned char sequence =
            *reinterpret_cast<const volatile unsigned char*>(&unreliableSequence);
        observed->code = static_cast<unsigned char>(sequence + 0x40u);
        unreliableSequence = (unreliableSequence + 1u) & 0x3fu;
        SendRecord(record);
        return 1;
    }
    const unsigned char sequence =
        *reinterpret_cast<const volatile unsigned char*>(&reliableSequence);
    observed->code = static_cast<unsigned char>(sequence + 0x80u);
    reliableSequence = (reliableSequence + 1u) & 0x3fu;
    const int sent = AdvanceSendWindow(record);
    return sent > 0 ? sent : 1;
}

// 0x0084EF70: retain held slot/stride, then reload ring fields after copying.
int DatagramSessionControl::Accept(const unsigned char* record) volatile {
    const unsigned char sequence =
        reinterpret_cast<const volatile RingRecord*>(record)->code;
    unsigned head;
    int stride;
    if (sequence >= 0x40u && sequence < 0x80u) {
        const int size = receiveRingBytes;
        const unsigned tail = receiveTail;
        head = receiveHead;
        const int used = static_cast<int>(static_cast<unsigned>(size) - tail + head) % size;
        stride = receiveStride;
        const int freeBytes = static_cast<int>(static_cast<unsigned>(size) - static_cast<unsigned>(used));
        if (freeBytes / stride <= receiveReserve) return -1;
        receivedUnreliableSequence = static_cast<int>(sequence) - 0x40;
    } else {
        head = receiveHead;
        stride = receiveStride;
        const int next = static_cast<int>(static_cast<unsigned>(stride) + head) % receiveRingBytes;
        if (next == static_cast<int>(receiveTail)) return -1;
        const int expected = unk_dc;
        const int got = static_cast<int>(sequence) - 0x80;
        if (got != static_cast<int>((static_cast<unsigned>(expected) + 1u) & 0x3fu)) {
            return got == expected ? 1 : 0;
        }
        unk_dc = got;
    }
    auto* const slot = reinterpret_cast<RingRecord*>(
        reinterpret_cast<unsigned>(receiveRecords) + head);
    CopyBlock(slot, record, static_cast<unsigned>(stride));
    const unsigned freshHead = receiveHead;
    const int freshStride = receiveStride;
    const int next = static_cast<int>(freshHead + static_cast<unsigned>(freshStride)) % receiveRingBytes;
    const unsigned depth = callbackDepth;
    ReceiveCallback* const callback = receiveCallback;
    callbackDepth = depth + 1u;
    receiveHead = static_cast<unsigned>(next);
    pending = pending | 1u;
    if (callback != nullptr) {
        const auto* const observed = static_cast<const volatile RingRecord*>(slot);
        const unsigned stamp = observed->stamp;
        const unsigned length = observed->length;
        callback(const_cast<DatagramSessionControl*>(this), slot->payload, length, stamp);
    }
    callbackDepth = callbackDepth - 1u;
    return 1;
}

// 0x0084F0E0: uninitialized sender16 followed by the normal-path GS cookie.
void DatagramSessionControl::ReceivePackets() volatile {
    volatile ReceiveFrame frame;
    frame.cookie = runtime::StackCookie::Capture();
    int accepted = 0;
    if (state >= 1) {
        do {
            if (state > 3 || accepted < 0) break;
            const unsigned head = receiveHead;
            auto* const record = reinterpret_cast<RingRecord*>(
                reinterpret_cast<unsigned>(receiveRecords) + head);
            void* const channel = connection;
            const int room = receiveStride;
            frame.length = 16;
            const int got = SocketRecordPrefix::ReceiveDatagram(
                reinterpret_cast<SocketRecordPrefix*>(channel),
                reinterpret_cast<char*>(&record->code), room, 0,
                const_cast<unsigned char*>(frame.sender), const_cast<int*>(&frame.length));
            if (got <= 0) {
                if (got < 0) state = 4;
                break;
            }
            auto* const observed = static_cast<volatile RingRecord*>(record);
            observed->length = static_cast<unsigned>(got);
            const unsigned b8 = frame.sender[8];
            const unsigned b9 = frame.sender[9];
            const unsigned b10 = frame.sender[10];
            const unsigned b11 = frame.sender[11];
            const unsigned char code = observed->code;
            observed->stamp = (b8 << 24) | (b9 << 16) | (b10 << 8) | b11;
            if (code >= 0x10u && code <= 0x3fu) {
                Receive(const_cast<unsigned char*>(frame.sender),
                         reinterpret_cast<const unsigned char*>(record));
            } else if (code >= 0xc0u) {
                const unsigned index = sendTail;
                const auto* const marked = reinterpret_cast<const volatile RingRecord*>(
                    reinterpret_cast<unsigned>(sendRecords) + index);
                const int expected = static_cast<int>(marked->code) - 0x80;
                if (static_cast<int>(code) - 0xc0 == expected) {
                    sendTail = static_cast<unsigned>(static_cast<int>(
                        static_cast<unsigned>(sendStride) + index) % sendRingBytes);
                }
            } else {
                accepted = Accept(reinterpret_cast<const unsigned char*>(record));
                if (accepted == 1) {
                    const unsigned char again = observed->code;
                    if (again >= 0x80u && again < 0xc0u) {
                        Send(static_cast<unsigned char>(again + 0x40u));
                    }
                }
            }
        } while (state >= 1);
    }
    runtime::StackCookie::Check(frame.cookie);
}

// 0x0084F240, also the block in Poll: unsigned elapsed retry, fresh stamp.
void DatagramSessionControl::Resend() volatile {
    if (state != 3) return;
    const unsigned tail = sendTail;
    if (sendHead == tail) return;
    auto* const record = reinterpret_cast<RingRecord*>(
        reinterpret_cast<unsigned>(sendRecords) + tail);
    auto* const observed = static_cast<volatile RingRecord*>(record);
    if (observed->stamp != 0u) {
        const unsigned now = time::TickCount();
        const unsigned stamp = observed->stamp;
        if (now - stamp < 250u) return;
    }
    if (SendRecord(record) >= 0) observed->stamp = time::TickCount();
}

// 0x0084F2C0: callback pointers are held before publishing nesting changes.
void DatagramSessionControl::Poll() volatile {
    const int initial = state;
    if (initial == 1 || initial == 2) KeepAlive();
    ReceivePackets();
    if (state == 3) {
        const unsigned head = sendHead;
        if (head == sendTail) {
            const unsigned now = time::TickCount();
            if (now > lastSend + 5000u) Send(0x13);
        }
        Resend();
    }
    if (callbackDepth == 0u) {
        const unsigned bits = pending;
        if (bits != 0u) {
            const unsigned depth = callbackDepth;
            NotifyCallback* const notify = notifyCallback;
            callbackDepth = depth + 1u;
            if (notify != nullptr) notify(const_cast<DatagramSessionControl*>(this), bits);
            callbackDepth = callbackDepth - 1u;
            pending = 0u;
        }
    }
}

// 0x0084F460: goodbye precedes socket close, lock deletion, and three frees.
void DatagramSessionControl::Close() volatile {
    if (state == 3) {
        Send(0x14);
        unk_98 = 0u;
        state = 4;
    }
    void* const channel = connection;
    if (channel != nullptr) {
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(channel));
        connection = nullptr;
        socketMirror = nullptr;
    }
    SessionLock::Destroy(const_cast<unsigned char*>(section));
    ::nfs::memory::HeapFree(receiveRecords);
    ::nfs::memory::HeapFree(sendRecords);
    ::nfs::memory::HeapFree(const_cast<DatagramSessionControl*>(this));
}
}  // namespace nfs::net
