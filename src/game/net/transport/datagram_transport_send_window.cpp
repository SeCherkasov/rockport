#include "game/net/transport/datagramtransportprefix.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::time { unsigned TickCount(); }
namespace nfs::net {
namespace {
typedef unsigned Word __attribute__((may_alias));
using SendHook = void(void*, const void*, int, int);
unsigned LoadRecordWord(const unsigned char* record) {
    return *reinterpret_cast<const volatile Word*>(record);
}
int Add(int left, int right) {
    return static_cast<int>(static_cast<unsigned>(left) + static_cast<unsigned>(right));
}
int Subtract(int left, int right) {
    return static_cast<int>(static_cast<unsigned>(left) - static_cast<unsigned>(right));
}
volatile unsigned& RepeatLimit() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090D3E4));
}
unsigned FrameCookie() {
    return ::nfs::runtime::ReadSecurityCookie();
}

// The length passed to the callback is retained separately from the copy's
// fresh read. The two native append sites read the frame length in different
// positions relative to the repeat-count store and record-length read.
unsigned AppendRepeated(volatile DatagramTransportPrefix* owner,
                        volatile unsigned* frame, const unsigned char* record,
                        SendHook* hook, int callback_length, bool older) {
    if (hook != nullptr) {
        hook(const_cast<DatagramTransportPrefix*>(owner), record + 0x10,
             callback_length, 0);
    }
    unsigned length;
    unsigned copy_length;
    if (older) {
        const unsigned repeated = frame[2];
        length = frame[0];
        frame[2] = repeated + 0x10000000u;
        copy_length = LoadRecordWord(record);
    } else {
        frame[2] = frame[2] + 0x10000000u;
        copy_length = LoadRecordWord(record);
        length = frame[0];
    }
    auto* const bytes = reinterpret_cast<unsigned char*>(const_cast<unsigned*>(frame));
    ::nfs::CopyBlock(bytes + 0x10 + length, record + 0x10, copy_length);
    const unsigned before = frame[0];
    const unsigned after = before + LoadRecordWord(record);
    frame[0] = after;
    const unsigned char tail = *reinterpret_cast<const volatile unsigned char*>(record);
    *reinterpret_cast<volatile unsigned char*>(bytes + 0x10 + after) = tail;
    return frame[0];
}
}

// 84FEF0: EBX owner, no external stack words. Local frame is exactly 0x22C.
void DatagramTransportPrefix::FlushSendWindow() volatile {
    const unsigned cookie = FrameCookie();
    unsigned frame_storage[0x8b];
    volatile unsigned* const frame = frame_storage;
    int budget = 0x800;
    int at = send_read_cc;
    if (at != send_cursor_d0) {
        const unsigned char* const base = send_ring_d4;
        const int span = send_ring_bytes_c4;
        do {
            budget = Subtract(budget, static_cast<int>(LoadRecordWord(base + at)));
            const int stride = send_stride_c0;
            at = Add(stride, at) % span;
        } while (at != send_cursor_d0);
        if (budget < 0x100) {
            const unsigned now = ::nfs::time::TickCount();
            const unsigned elapsed = now - last_send_e4;
            if (elapsed > 0xfau) {
                budget = 0x100;
            } else if (budget <= 0) {
                ::nfs::runtime::StackCookie::CheckNative(cookie);
                return;
            }
        }
    }
    for (;;) {
        int room = budget >= 0x218 ? 0x218 : budget;
        int count = 0;
        while (room > 0) {
            const int cursor = send_cursor_d0;
            if (cursor == send_write_c8) {
                break;
            }
            const unsigned char* const record = send_ring_d4 + cursor;
            room = Add(room, Subtract(-1, static_cast<int>(LoadRecordWord(record))));
            if (count > 0 && room <= 0) {
                break;
            }
            const int stride = send_stride_c0;
            const int span = send_ring_bytes_c4;
            send_cursor_d0 = Add(stride, cursor) % span;
            ++count;
            if (static_cast<int>(LoadRecordWord(record)) > 0xfa || count >= 8) {
                break;
            }
        }
        if (count == 0) {
            break;
        }
        const int stride = send_stride_c0;
        const int span = send_ring_bytes_c4;
        const int cursor = send_cursor_d0;
        int index = Add(Subtract(cursor, stride), span) % span;
        const unsigned char* record = send_ring_d4 + index;
        const unsigned copy_length = LoadRecordWord(record) + 0x10u;
        ::nfs::CopyBlock(frame_storage, record, copy_length);
        for (int remaining = count - 1; remaining > 0; --remaining) {
            const int previous_span = send_ring_bytes_c4;
            const int previous_stride = send_stride_c0;
            index = Add(Subtract(previous_span, previous_stride), index) % previous_span;
            record = send_ring_d4 + index;
            SendHook* const hook = send_38;
            const int length = hook != nullptr ? static_cast<int>(LoadRecordWord(record)) : 0;
            frame[0] = AppendRepeated(this, frame, record, hook, length, false) + 1u;
        }
        if (index == send_read_cc) {
            RepeatLimit() = 0x20000000u;
        } else {
            for (;;) {
                const unsigned repeated = frame[2];
                if (repeated > RepeatLimit()) {
                    break;
                }
                const int previous_span = send_ring_bytes_c4;
                const int previous_stride = send_stride_c0;
                index = Add(Subtract(previous_span, previous_stride), index) % previous_span;
                record = send_ring_d4 + index;
                const int length = static_cast<int>(LoadRecordWord(record));
                const unsigned payload_length = frame[0];
                if (Add(length, static_cast<int>(payload_length)) > 0x40) {
                    break;
                }
                SendHook* const hook = send_38;
                const unsigned appended = AppendRepeated(this, frame, record, hook, length, true);
                const int head = send_read_cc;
                frame[0] = appended + 1u;
                if (index == head) {
                    break;
                }
            }
            if (index == send_read_cc) {
                RepeatLimit() = 0x20000000u;
            } else {
                const unsigned limit = RepeatLimit();
                RepeatLimit() = limit < 0x80000000u ? limit + limit : 0xf0000000u;
            }
        }
        const unsigned sequence = static_cast<unsigned>(generation_b0);
        const int length = static_cast<int>(frame[0] + 8u);
        acknowledged_b8 = sequence;
        frame[3] = sequence - 1u;
        SocketRecordPrefix* const socket = socket_80;
        const int sent = SocketRecordPrefix::SendPacket(socket, frame_storage + 2,
            length, 0, const_cast<unsigned*>(peer_address_84), 0x10);
        if (sent != length) {
            last_error_e0 = sent;
            break;
        }
        const unsigned now = ::nfs::time::TickCount();
        const unsigned bytes = sent_bytes_5c;
        const unsigned packets = sent_packets_64;
        last_send_e4 = now;
        const unsigned repeated = frame[2];
        sent_bytes_5c = bytes + static_cast<unsigned>(length);
        sent_packets_64 = packets + 1u;
        if (repeated >= 0x100u) {
            payload_total_bc = 0;
        }
        if (sent < 0) {
            break;
        }
        budget = Subtract(budget, static_cast<int>(frame[0]));
        if (budget <= 0) {
            break;
        }
    }
    ::nfs::runtime::StackCookie::CheckNative(cookie);
}

// 850500: ECX owner; only the stalled-window branch reads the send cursor.
void DatagramTransportPrefix::RetrySendWindow() volatile {
    const unsigned cookie = FrameCookie();
    const int head = send_read_cc;
    const int sent = send_write_c8;
    if (head != sent) {
        const int position = send_cursor_d0;
        if (position == sent) {
            const int span = send_ring_bytes_c4;
            const int stride = send_stride_c0;
            send_cursor_d0 = Add(Subtract(span, stride), position) % span;
            FlushSendWindow();
            ::nfs::runtime::StackCookie::CheckNative(cookie);
            return;
        }
    }
    unsigned record[0x8a];
    volatile unsigned* const words = record;
    words[2] = send_sequence_d8;
    const unsigned acknowledged = static_cast<unsigned>(generation_b0);
    acknowledged_b8 = acknowledged;
    words[3] = acknowledged - 1u;
    words[0] = 0u;
    SendRecord(record);
    ::nfs::runtime::StackCookie::CheckNative(cookie);
}
}  // namespace nfs::net
