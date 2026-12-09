#include "game/net/transport/datagramtransportprefix.h"
#include "core/fill.h"
#include "game/net/transport/datagram_record.h"

namespace nfs::net {
namespace {
struct __attribute__((packed, may_alias)) WireRecord {
    volatile unsigned length;
    volatile unsigned source;
    volatile unsigned sequence;
    volatile unsigned generation;
};
int Add(int left, int right) {
    return static_cast<int>(static_cast<unsigned>(left) + static_cast<unsigned>(right));
}
int Subtract(int left, int right) {
    return static_cast<int>(static_cast<unsigned>(left) - static_cast<unsigned>(right));
}
}

// 850270: the record is held from EAX; owner arrives in ECX, no stack words.
void DatagramTransportPrefix::AcknowledgeSendWindow(void* record) volatile {
    auto* const packet = static_cast<WireRecord*>(record);
    const bool restart = packet->sequence == 4u;
    unsigned acknowledged = packet->generation;
    if (restart) {
        --acknowledged;
    }
    const int initial_head = send_read_cc;
    // 85028A head read must finish before 850290 samples the stop cell.
    asm volatile("" ::: "memory");
    if (initial_head != send_write_c8) {
        const unsigned char* const ring = send_ring_d4;
        for (;;) {
            const int head = send_read_cc;
            const auto* const queued = reinterpret_cast<const WireRecord*>(ring + head);
            if (acknowledged < queued->sequence) {
                break;
            }
            const int cursor = send_cursor_d0;
            if (cursor == head) {
                const int stride = send_stride_c0;
                const int span = send_ring_bytes_c4;
                send_cursor_d0 = Add(stride, cursor) % span;
            }
            const int stride = send_stride_c0;
            const int span = send_ring_bytes_c4;
            const int next = Add(stride, head) % span;
            send_read_cc = next;
            if (next == send_write_c8) {
                break;
            }
        }
    }
    if (restart) {
        send_cursor_d0 = send_read_cc;
        FlushSendWindow();
    }
}

// 850310 re-reads its original S4 pointer cell after loss writes and REP.
// Direct callers own a private pointer cell for the entire operation.
int DatagramTransportPrefix::ReceiveRecord(void* const volatile& record_cell) volatile {
    const int write = record_write_a4;
    const int stride = record_stride_9c;
    const int span = record_ring_bytes_a0;
    const int read = record_read_a8;
    auto* const validation_record = static_cast<DatagramRecordHeader*>(record_cell);
    // Retain the installed malformed-record/ring checks before the native path.
    if (stride < static_cast<int>(sizeof(DatagramRecordHeader)) ||
        stride > static_cast<int>(sizeof(DatagramRecord)) ||
        span <= 0 || span % stride != 0 || write < 0 || write >= span ||
        read < 0 || read >= span || write % stride != 0 ||
        read % stride != 0 || write > span - stride ||
        read > span - stride || record_ring_ac == nullptr ||
        validation_record->length_00 < 0 ||
        validation_record->length_00 > static_cast<int>(
            sizeof(DatagramRecord::payload)) ||
        validation_record->length_00 > stride - static_cast<int>(sizeof(*validation_record))) {
        return 0;
    }
    if (Add(write, stride) % span == read) {
        return 2;
    }
    auto* const initial = static_cast<WireRecord*>(record_cell);
    const unsigned sequence = initial->sequence;
    if (sequence >= 0x80u && sequence < 0x100u) {
        const int used = Add(Subtract(span, read), write) % span;
        const unsigned expected = static_cast<unsigned>(expected_b4);
        const int available = Subtract(span, used) / record_stride_9c;
        const unsigned gap = (sequence - expected) & 0x7fu;
        if (sequence > expected || gap < 0x20u) {
            lost_6c = Add(lost_6c, static_cast<int>(gap));
        }
        auto* const reread = static_cast<WireRecord*>(record_cell);
        unsigned next = reread->sequence + 1u;
        expected_b4 = static_cast<int>(next);
        if (next >= 0x100u) {
            next -= 0x80u;
            expected_b4 = static_cast<int>(next);
        }
        if (available <= 4) {
            return 2;
        }
    } else {
        const unsigned generation = static_cast<unsigned>(generation_b0);
        if (sequence < generation) {
            return 0;
        }
        if (sequence > generation) {
            const int lost = lost_6c;
            lost_6c = static_cast<int>(static_cast<unsigned>(lost) + sequence - generation);
            initial->sequence = 4u;
            const unsigned current_generation = static_cast<unsigned>(generation_b0);
            initial->generation = current_generation;
            initial->length = 0u;
            SendRecord(initial);
            return -1;
        }
        if (initial->length == 0u) {
            return 0;
        }
    }
    unsigned char* const ring = record_ring_ac;
    void* const source = record_cell;
    unsigned char* const slot = ring + write;
    const unsigned copy_length = static_cast<unsigned>(record_stride_9c);
    ::nfs::CopyBlock(slot, source, copy_length);

    const int depth = callback_depth_f0;
    const int current_write = record_write_a4;
    callback_depth_f0 = Add(depth, 1);
    const int step = record_stride_9c;
    const int numerator = Add(step, current_write);
    const int current_span = record_ring_bytes_a0;
    const int next_write = numerator % current_span;
    auto* const after_copy = static_cast<WireRecord*>(record_cell);
    record_write_a4 = next_write;
    auto* const stored = reinterpret_cast<WireRecord*>(slot);
    if (after_copy->sequence >= 0x100u) {
        const int generation = generation_b0;
        const int payload = payload_total_bc;
        generation_b0 = Add(generation, 1);
        const unsigned stored_length = stored->length;
        payload_total_bc = static_cast<int>(static_cast<unsigned>(payload) + stored_length);
    }
    const unsigned pending = pending_f4;
    DatagramReceiveFn* const sink = receive_3c;
    pending_f4 = pending | 1u;
    if (sink != nullptr) {
        const unsigned source_tag = stored->source;
        const unsigned length = stored->length;
        sink(const_cast<DatagramTransportPrefix*>(this), slot + 0x10, length, source_tag);
    }
    callback_depth_f0 = Subtract(callback_depth_f0, 1);
    return 1;
}
}  // namespace nfs::net
