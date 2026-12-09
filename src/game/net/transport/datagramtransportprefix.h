#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::net {
struct SocketRecordPrefix;

// 85048A supplies the connection, copied payload, length and source DWORDs.
using DatagramReceiveFn = void(void*, void*, unsigned, unsigned);

// Fields used by 850310 and written by 851720. The stride is derived from
// the caller's datagram size; these members imply no ring or packet bound.
struct __attribute__((may_alias)) DatagramTransportPrefix {
    __attribute__((noipa, force_align_arg_pointer)) int Shutdown() volatile;
    __attribute__((noipa, force_align_arg_pointer)) int Reset() volatile;
    __attribute__((noipa, force_align_arg_pointer)) void Unlink() volatile;
    __attribute__((noipa, force_align_arg_pointer)) void Destroy() volatile;
    __attribute__((noipa, force_align_arg_pointer)) int SendRecord(void* record) volatile;
    __attribute__((noipa, force_align_arg_pointer)) void ReceiveControl(void* record, void* peer) volatile;
    __attribute__((noipa, force_align_arg_pointer)) void FlushSendWindow() volatile;
    __attribute__((noipa, force_align_arg_pointer)) void RetrySendWindow() volatile;
    __attribute__((noipa, force_align_arg_pointer)) void AcknowledgeSendWindow(void* record) volatile;
    __attribute__((noipa, force_align_arg_pointer)) int ReceiveRecord(void* const volatile& record_cell) volatile;
    void PostOpenRequest() volatile;
    void PostRefusal() volatile;
    unsigned char pad_00[0x38];
    void (*send_38)(void*, const void*, int, int);
    DatagramReceiveFn* receive_3c;
    unsigned char pad_40[8];
    SocketRecordPrefix* socket_mirror_48;
    unsigned char pad_4c[0x10];
    unsigned sent_bytes_5c;
    unsigned char pad_60[4];
    unsigned sent_packets_64;
    unsigned char pad_68[4];
    int lost_6c;
    unsigned char pad_70[0xc];
    DatagramTransportPrefix* link_7c;
    SocketRecordPrefix* socket_80;
    unsigned peer_address_84[4];
    int state_94;
    unsigned handle_98;
    int record_stride_9c;
    int record_ring_bytes_a0;
    int record_write_a4;
    int record_read_a8;
    unsigned char* record_ring_ac;
    int generation_b0;
    int expected_b4;
    unsigned acknowledged_b8;
    int payload_total_bc;
    int send_stride_c0;
    int send_ring_bytes_c4;
    int send_write_c8; // Signed cursor operands used by the original IDIV.
    int send_read_cc;
    int send_cursor_d0;
    unsigned char* send_ring_d4;
    unsigned send_sequence_d8; // The original loads and increments this DWORD.
    unsigned send_reliable_sequence_dc; // The original compares this DWORD unsigned.
    int last_error_e0;
    unsigned last_send_e4;
    unsigned last_receive_e8;
    unsigned char pad_ec[4];
    int callback_depth_f0;
    unsigned pending_f4;
    unsigned pending_value_f8; // DWORD passed by the installed 850E60 setter.
private:
    __attribute__((noipa, force_align_arg_pointer)) void PostControl(unsigned kind) volatile;
};
// Table entries retain their native cdecl1 slots; shutdown has ECX input.
int NFS_THISCALL ShutdownTransport_84fda0(DatagramTransportPrefix* transport);
int ResetTransport_851020(DatagramTransportPrefix* transport);
void DestroyTransport_850de0(DatagramTransportPrefix* transport);
static_assert(offsetof(DatagramTransportPrefix, socket_mirror_48) == 0x48);
static_assert(offsetof(DatagramTransportPrefix, link_7c) == 0x7c);
static_assert(offsetof(DatagramTransportPrefix, socket_80) == 0x80);
static_assert(offsetof(DatagramTransportPrefix, state_94) == 0x94);
static_assert(offsetof(DatagramTransportPrefix, handle_98) == 0x98);
static_assert(offsetof(DatagramTransportPrefix, send_38) == 0x38);
static_assert(offsetof(DatagramTransportPrefix, acknowledged_b8) == 0xb8);
static_assert(offsetof(DatagramTransportPrefix, receive_3c) == 0x3c);
static_assert(offsetof(DatagramTransportPrefix, lost_6c) == 0x6c);
static_assert(offsetof(DatagramTransportPrefix, record_stride_9c) == 0x9c);
static_assert(offsetof(DatagramTransportPrefix, record_ring_bytes_a0) == 0xa0);
static_assert(offsetof(DatagramTransportPrefix, record_write_a4) == 0xa4);
static_assert(offsetof(DatagramTransportPrefix, record_read_a8) == 0xa8);
static_assert(offsetof(DatagramTransportPrefix, record_ring_ac) == 0xac);
static_assert(offsetof(DatagramTransportPrefix, generation_b0) == 0xb0);
static_assert(offsetof(DatagramTransportPrefix, expected_b4) == 0xb4);
static_assert(offsetof(DatagramTransportPrefix, payload_total_bc) == 0xbc);
static_assert(offsetof(DatagramTransportPrefix, send_stride_c0) == 0xc0);
static_assert(offsetof(DatagramTransportPrefix, send_ring_bytes_c4) == 0xc4);
static_assert(offsetof(DatagramTransportPrefix, send_write_c8) == 0xc8);
static_assert(offsetof(DatagramTransportPrefix, send_read_cc) == 0xcc);
static_assert(offsetof(DatagramTransportPrefix, send_cursor_d0) == 0xd0);
static_assert(offsetof(DatagramTransportPrefix, send_ring_d4) == 0xd4);
static_assert(offsetof(DatagramTransportPrefix, send_sequence_d8) == 0xd8);
static_assert(offsetof(DatagramTransportPrefix, send_reliable_sequence_dc) == 0xdc);
static_assert(offsetof(DatagramTransportPrefix, last_error_e0) == 0xe0);
static_assert(offsetof(DatagramTransportPrefix, last_send_e4) == 0xe4);
static_assert(offsetof(DatagramTransportPrefix, last_receive_e8) == 0xe8);
static_assert(offsetof(DatagramTransportPrefix, pad_ec) == 0xec);
static_assert(offsetof(DatagramTransportPrefix, callback_depth_f0) == 0xf0);
static_assert(offsetof(DatagramTransportPrefix, pending_f4) == 0xf4);
static_assert(offsetof(DatagramTransportPrefix, pending_value_f8) == 0xf8);

}  // namespace nfs::net
