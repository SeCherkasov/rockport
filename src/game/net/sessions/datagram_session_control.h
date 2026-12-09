#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::net {
// Borrowed prefix consumed by datagram control. This view does not establish
// the complete connection extent or ownership of its socket and address.
struct __attribute__((may_alias)) DatagramSessionControl {
    using ReceiveCallback = void(void* session, void* payload, unsigned length, unsigned stamp);
    using NotifyCallback = void(void* session, unsigned bits);
    unsigned table[14];
    unsigned unk_38;
    ReceiveCallback* receiveCallback;
    unsigned char unk_40[8];
    void* socketMirror;
    unsigned tag;
    unsigned char unk_50[0xc];
    unsigned sentBytes;
    unsigned unk_60;
    unsigned sentPackets;
    unsigned char unk_68[8];
    unsigned localHost;
    unsigned peerHost;
    unsigned short localPort;
    unsigned short peerPort;
    unsigned unk_7c;
    void* connection;
    unsigned peerAddress[4];
    int state;
    unsigned unk_98;
    int receiveStride;
    int receiveReserve;
    int receiveRingBytes;
    unsigned receiveHead;
    unsigned receiveTail;
    void* receiveRecords;
    int sendStride;
    int sendRingBytes;
    unsigned sendHead;
    unsigned sendTail;
    void* sendRecords;
    unsigned lastSend;
    unsigned lastHeard;
    unsigned unreliableSequence;
    int receivedUnreliableSequence;
    unsigned reliableSequence;
    int unk_dc;
    unsigned char unk_e0[0x110];
    unsigned char section[0x24];
    unsigned callbackDepth;
    unsigned pending;
    NotifyCallback* notifyCallback;

    static DatagramSessionControl& Borrow(void* session) {
        return *static_cast<DatagramSessionControl*>(session);
    }
    void* SetNotify(NotifyCallback* callback) volatile;
    int Disconnect() volatile;
    int State() const volatile;
    int Peek(void* destination, int limit, const void* tagCell) volatile;
    int Read(void* destination, int limit, void* tag) volatile;
    int OpenPassive(const char* text, void* portCell) volatile;
    int OpenActive(const char* text, void* portCell) volatile;
    static void* Create(int payload, int slots, int records);
    int AdvanceSendWindow(void* record) volatile;
    int PumpIfFree() volatile;
    int Queue(const void* data, int length, unsigned flags) volatile;
    int Accept(const unsigned char* record) volatile;
    void ReceivePackets() volatile;
    void Resend() volatile;
    void Poll() volatile;
    void Close() volatile;
    void LearnPeer(const void* address) volatile;
    void ResetTimers() volatile;
    int SendRecord(const void* record) volatile;
    void Idle() volatile;
    int SayGoodbye() volatile;
    void Send(int code) volatile;
    void KeepAlive() volatile;
    void Receive(const void* address, const unsigned char* packet) volatile;
private:
    void CopyPeer(const void* address) volatile;
};
static_assert(offsetof(DatagramSessionControl, sentBytes) == 0x5c);
static_assert(offsetof(DatagramSessionControl, sentPackets) == 0x64);
static_assert(offsetof(DatagramSessionControl, connection) == 0x80);
static_assert(offsetof(DatagramSessionControl, peerAddress) == 0x84);
static_assert(offsetof(DatagramSessionControl, state) == 0x94);
static_assert(offsetof(DatagramSessionControl, lastSend) == 0xc8);
static_assert(offsetof(DatagramSessionControl, lastHeard) == 0xcc);
static_assert(offsetof(DatagramSessionControl, localHost) == 0x70);
static_assert(offsetof(DatagramSessionControl, peerHost) == 0x74);
static_assert(offsetof(DatagramSessionControl, localPort) == 0x78);
static_assert(offsetof(DatagramSessionControl, peerPort) == 0x7a);
static_assert(offsetof(DatagramSessionControl, unk_98) == 0x98);
static_assert(offsetof(DatagramSessionControl, receiveHead) == 0xa8);
static_assert(offsetof(DatagramSessionControl, receiveTail) == 0xac);
static_assert(offsetof(DatagramSessionControl, sendHead) == 0xbc);
static_assert(offsetof(DatagramSessionControl, sendTail) == 0xc0);
static_assert(offsetof(DatagramSessionControl, sendRecords) == 0xc4);
static_assert(offsetof(DatagramSessionControl, unk_dc) == 0xdc);
static_assert(offsetof(DatagramSessionControl, table) == 0);
static_assert(offsetof(DatagramSessionControl, tag) == 0x4c);
static_assert(offsetof(DatagramSessionControl, receiveCallback) == 0x3c);
static_assert(offsetof(DatagramSessionControl, socketMirror) == 0x48);
static_assert(offsetof(DatagramSessionControl, receiveStride) == 0x9c);
static_assert(offsetof(DatagramSessionControl, receiveReserve) == 0xa0);
static_assert(offsetof(DatagramSessionControl, receiveRingBytes) == 0xa4);
static_assert(offsetof(DatagramSessionControl, receiveRecords) == 0xb0);
static_assert(offsetof(DatagramSessionControl, sendStride) == 0xb4);
static_assert(offsetof(DatagramSessionControl, sendRingBytes) == 0xb8);
static_assert(offsetof(DatagramSessionControl, unreliableSequence) == 0xd0);
static_assert(offsetof(DatagramSessionControl, receivedUnreliableSequence) == 0xd4);
static_assert(offsetof(DatagramSessionControl, reliableSequence) == 0xd8);
static_assert(offsetof(DatagramSessionControl, section) == 0x1f0);
static_assert(offsetof(DatagramSessionControl, callbackDepth) == 0x214);
static_assert(offsetof(DatagramSessionControl, pending) == 0x218);
static_assert(offsetof(DatagramSessionControl, notifyCallback) == 0x21c);
static_assert(sizeof(DatagramSessionControl) == 0x220);
// Ordinary table entries preserve their cdecl4/cdecl1 physical contracts.
void* Create_84fad0(int payload, int slots, int records);
int PumpIfFree_84f3c0(int unusedFirst, int unusedSecond, void* session);
int Send_84f5d0(void* session, const void* data, int length, unsigned flags);
void Close_84f460(void* session);
void* SetField_84f4e0(void* session, unsigned value);
int Unsupported_84f500();
void NFS_THISCALL Nothing_84f510(void*);
int Disconnect_84f520(void* session);
int Disconnect_84f550(void* session);
int MapState_84f580(void* session);
unsigned Tick_84f5c0();
int ReadEntry_84f6d0(void* session, void* destination, int limit, unsigned* tag);
int ReadEntryThenAdvance_84f730(void* session, void* destination, int limit, unsigned* tag);
int OpenListenSocket_84f780(void* session, const char* text);
int OpenSessionSocket_84f930(void* session, const char* text);
}  // namespace nfs::net
