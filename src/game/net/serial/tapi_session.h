#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::net {

struct SerialTransport;

// The TAPI worker owns its application/line and its serial transport.
// Its first 0x7c bytes retain the original flat dispatch record.
struct TapiSession {
    static TapiSession& From(void* storage) {
        return *static_cast<TapiSession*>(storage);
    }

    struct Dispatch {
        void* (*create)(unsigned, unsigned, unsigned);
        int (*destroy)(void*);
        int (*list_devices)(void*, const char*, char*, int, char);
        void (*unused_operation)();
        int (*listen)(void*, const char*);
        int (*stop_transport)(void*);
        int (*dial)(void*, const char*);
        int (*disconnect)(void*);
        void (*unused_info)();
        int (*state)(void*);
        unsigned (*ticks)();
        int (*send)(void*, const void*, unsigned);
        int (*peek)(void*, void*, int, unsigned*);
        int (*receive)(void*, void*, int, unsigned*);
    } dispatch;
    unsigned char unk_38[0x44];
    SerialTransport* transport;
    unsigned device_index;
    unsigned device_count;
    unsigned application;
    unsigned line;
    unsigned call;
    volatile int state;
    int request_result;
    char destination[0x100];
    unsigned thread_id;

    static void* Create(unsigned datagram, unsigned receive_count, unsigned send_count);
    static int Run(void* session);
    static int Destroy(void* session);
    static int ListDevices(void* session, const char* name, char* out,
                           int capacity, char separator);
    static int Listen(void* session, const char* device);
    static int Dial(void* session, const char* number);
    static int Disconnect(void* session);
    static int State(void* session);
    static int ForwardPacket(void* session, const void* source, unsigned length);
    static int StopTransport(void* session);
    static int Peek(void* session, void* out, int capacity, unsigned* tag);
    static int Receive(void* session, void* out, int capacity, unsigned* tag);
    static void UnusedOperation();
    static void UnusedInfo();
    static int NFS_REGPARM3 CloseLine(unsigned line);
    static int DeviceId(unsigned line);
    static long OpenLine(unsigned device, unsigned application, unsigned* line,
                         void* instance, int privileges, int media);
    static long PlaceCall(const char* number, unsigned line, unsigned* call,
                          unsigned country);
    static long OpenLineIncoming(const volatile unsigned* cells, unsigned device,
                                 unsigned application);
    static long PlaceCallIncoming(const volatile unsigned* cells,
                                  const char* number);
    static void NFS_STDCALL LineEvent(unsigned device, unsigned message,
                                      void* instance, unsigned state,
                                      unsigned param2, unsigned param3);
    static long OpenLineEntry(unsigned* line, void* instance, int privileges,
                              int media);
    static long PlaceCallEntry(unsigned line, unsigned* call,
                               unsigned country);
};

static_assert(offsetof(TapiSession, transport) == 0x7c);
static_assert(sizeof(TapiSession::Dispatch) == 0x38);
static_assert(offsetof(TapiSession, application) == 0x88);
static_assert(offsetof(TapiSession, state) == 0x94);
static_assert(offsetof(TapiSession, destination) == 0x9c);
static_assert(offsetof(TapiSession, thread_id) == 0x19c);
static_assert(sizeof(TapiSession) == 0x1a0);

}  // namespace nfs::net
