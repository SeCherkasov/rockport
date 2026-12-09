#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::net {

// The dispatch prefix and packet/ring storage retain their physical layout.
// Names are limited to fields established by the port and worker operations.
struct SerialTransport {
    static SerialTransport& From(void* storage) {
        return *static_cast<SerialTransport*>(storage);
    }

    struct Dispatch {
        void* (*create)(unsigned, unsigned, unsigned);
        void (*destroy)(void*);
        int (*list_ports)(void*, const char*, char*, int, char);
        void (*unused_operation)();
        int (*listen)(void*, const char*);
        int (*stop)(void*);
        int (*connect)(void*, const char*);
        int (*disconnect)(void*);
        void (*unused_info)();
        int (*state)(const void*);
        unsigned (*ticks)();
        int (*send)(void*, const void*, unsigned);
        int (*peek)(void*, void*, int, unsigned*);
        int (*receive)(void*, void*, int, unsigned*);
    } dispatch;
    using SendListener = void(void* transport, void* data, int length, int zero);
    using ReceiveListener = void(void* transport, unsigned char* data,
                                 unsigned length, unsigned tag);
    SendListener* send_listener;
    ReceiveListener* receive_listener;
    unsigned char unk_40[0x40];
    void* port;
    unsigned char read_overlapped[0x14];
    unsigned char event_overlapped[0x14];
    unsigned char write_overlapped[0x14];
    unsigned read_count;
    unsigned event_mask;
    unsigned write_count;
    unsigned creating_thread_id;
    volatile int state;
    unsigned connection_key;
    int receive_stride;
    int receive_capacity;
    int receive_head;
    int receive_tail;
    unsigned char* receive_ring;
    unsigned expected_sequence;
    int send_stride;
    int send_capacity;
    int send_tail;
    int send_head;
    int send_cursor;
    unsigned char* send_ring;
    unsigned next_sequence;
    unsigned char read_buffer[0x800];
    int held_bytes;
    unsigned char write_buffer[0x1000];
    int write_capacity;
    int pending_bytes;
    unsigned write_half;
    unsigned last_send_time;
    unsigned last_receive_time;
    unsigned char lock[0x18];
    volatile int listener_busy;
    unsigned pending_notification;
    using Notify = void(void* transport, unsigned value);
    Notify* notify;

    static void* Create(unsigned datagram, unsigned receive_count,
                         unsigned send_count);
    static void Destroy(void* transport);
    static int Open(void* transport, const char* name);
    static int Run(void* transport);
    static int ReadFrame(void* transport, void* frame);
    static int ReadFrameEntry(void* frame);
    static int ReadFrameIncoming(void* transport, void* const volatile* frame_cell);
    static void Reset(void* transport);
    static void ResetEntry();
    static int State(const void* transport);
    static int Listen(void* transport, const char* name);
    static int Connect(void* transport, const char* name);
    static int Stop(void* transport);
    static int Peek(void* transport, void* out, int capacity, unsigned* tag);
    static int Receive(void* transport, void* out, int capacity, unsigned* tag);
    static int Send(void* transport, const void* source, unsigned length);
    static int Disconnect(void* transport);
    static void UnusedOperation();
    static void UnusedInfo();
    static int ListPorts(void* transport, const char* name, char* out,
                          int capacity, char separator);
    static int WriteFrame(unsigned char* packet, unsigned char* transport);
    static int WriteFrameEntry();
    static int NFS_THISCALL SendClose(void* transport);
    static int NFS_THISCALL SendOpen(void* transport);
    static int NFS_THISCALL SendMark(void* transport);
    static void NFS_REGPARM3 Answer(void* message, unsigned edx, void* transport);
    static void NFS_REGPARM3 AdvanceSendRing(void* transport);
    static void NFS_REGPARM3 RetireAcknowledged(void* message, unsigned edx,
                                              void* transport);
    static void Accept(unsigned char* packet, unsigned char* transport);
    static void AcceptEntry();
};

static_assert(offsetof(SerialTransport, port) == 0x80);
static_assert(sizeof(SerialTransport::Dispatch) == 0x38);
static_assert(offsetof(SerialTransport, send_listener) == 0x38);
static_assert(offsetof(SerialTransport, receive_listener) == 0x3c);
static_assert(offsetof(SerialTransport, read_overlapped) == 0x84);
static_assert(offsetof(SerialTransport, event_overlapped) == 0x98);
static_assert(offsetof(SerialTransport, write_overlapped) == 0xac);
static_assert(offsetof(SerialTransport, state) == 0xd0);
static_assert(offsetof(SerialTransport, receive_ring) == 0xe8);
static_assert(offsetof(SerialTransport, send_ring) == 0x104);
static_assert(offsetof(SerialTransport, read_buffer) == 0x10c);
static_assert(offsetof(SerialTransport, write_buffer) == 0x910);
static_assert(offsetof(SerialTransport, lock) == 0x1924);
static_assert(offsetof(SerialTransport, notify) == 0x1944);
static_assert(sizeof(SerialTransport) == 0x1948);

}  // namespace nfs::net
