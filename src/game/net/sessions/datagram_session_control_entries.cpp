#include "game/net/sessions/datagram_session_control.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::time {
unsigned TickCount();
}
namespace nfs::net {
namespace {
int AdvanceSendWindowBody(void* session, void* record) {
    return DatagramSessionControl::Borrow(session).AdvanceSendWindow(record);
}
int AcceptBody(void* session, const unsigned char* record) {
    return DatagramSessionControl::Borrow(session).Accept(record);
}
void PollBody(void* session) {
    DatagramSessionControl::Borrow(session).Poll();
}
void ResendBody(void* session) {
    DatagramSessionControl::Borrow(session).Resend();
}
void LearnPeerBody(void* session, const void* address) {
    DatagramSessionControl::Borrow(session).LearnPeer(address);
}
void ResetTimersBody(void* session) {
    DatagramSessionControl::Borrow(session).ResetTimers();
}
int SendRecordBody(const void* record, void* session) {
    return DatagramSessionControl::Borrow(session).SendRecord(record);
}
void IdleBody(void* session) {
    DatagramSessionControl::Borrow(session).Idle();
}
int SayGoodbyeBody(void* session) {
    return DatagramSessionControl::Borrow(session).SayGoodbye();
}
void SendControlBody(void* session, int code) {
    DatagramSessionControl::Borrow(session).Send(code);
}
void KeepAliveBody(void* session) {
    DatagramSessionControl::Borrow(session).KeepAlive();
}
void ReceiveControlBody(void* session, const void* address,
                        const unsigned char* packet) {
    DatagramSessionControl::Borrow(session).Receive(address, packet);
}
}
// Physical entries retain their observed register/stack shapes and RET0.
// SendRecord and SayGoodbye carry full EAX; the other returns are void.
NFS_TAKE_ESI_CDECL_R(1, void, SendControl_84ed50,
                     ([[maybe_unused]] int code), SendControlBody)
NFS_TAKE_EAX_CDECL_R(0, void, KeepAlive_84edc0, (), KeepAliveBody)
NFS_TAKE_EAX_EDI_CDECL_R(1, void, Control_84ee80,
                         ([[maybe_unused]] const unsigned char* packet),
                         ReceiveControlBody)
NFS_TAKE_ESI_CDECL_R(1, void, TakePeer_84ec30,
                     ([[maybe_unused]] const void* address), LearnPeerBody)
NFS_TAKE_ESI_CDECL_R(0, void, Reset_84ecc0, (), ResetTimersBody)
NFS_TAKE_EAX_EDI_CDECL_R(0, int, Send_84ed00, (), SendRecordBody)
NFS_TAKE_EAX_CDECL_R(0, void, Idle_84f0a0, (), IdleBody)
NFS_TAKE_EAX_CDECL_R(0, int, SayGoodbye_84f290, (), SayGoodbyeBody)
int Send_84f5d0(void* session, const void* data, int length, unsigned flags) {
    return DatagramSessionControl::Borrow(session).Queue(data, length, flags);
}
void Close_84f460(void* session) {
    DatagramSessionControl::Borrow(session).Close();
}
void NFS_THISCALL Receive_84f0e0(void* session) {
    DatagramSessionControl::Borrow(session).ReceivePackets();
}
NFS_TAKE_EBX_CDECL_R(1, int, Accept_84ef70,
                     ([[maybe_unused]] const unsigned char* record), AcceptBody)
NFS_TAKE_EAX_CDECL_R(0, void, Poll_84f2c0, (), PollBody)
NFS_TAKE_EAX_CDECL_R(0, void, Resend_84f240, (), ResendBody)
void* Create_84fad0(int payload, int slots, int records) {
    return DatagramSessionControl::Create(payload, slots, records);
}
int PumpIfFree_84f3c0(int, int, void* session) {
    return DatagramSessionControl::Borrow(session).PumpIfFree();
}
NFS_TAKE_ESI_EAX_CDECL_R(0, int, Advance_84f3f0,
                         ([[maybe_unused]] void* session,
                          [[maybe_unused]] void* record), AdvanceSendWindowBody)
void* SetField_84f4e0(void* session, unsigned value) {
    return DatagramSessionControl::Borrow(session).SetNotify(reinterpret_cast<DatagramSessionControl::NotifyCallback*>(value));
}
int Unsupported_84f500() {
    return -1;
}
void NFS_THISCALL Nothing_84f510(void*) {}
int Disconnect_84f520(void* session) {
    return DatagramSessionControl::Borrow(session).Disconnect();
}
int Disconnect_84f550(void* session) {
    return DatagramSessionControl::Borrow(session).Disconnect();
}
int MapState_84f580(void* session) {
    return DatagramSessionControl::Borrow(session).State();
}
unsigned Tick_84f5c0() {
    return ::nfs::time::TickCount();
}
int ReadEntryThenAdvance_84f730(void* session, void* destination, int limit, unsigned* tag) {
    return DatagramSessionControl::Borrow(session).Read(destination, limit, tag);
}

// These three fronts borrow the original caller argument cells, not copies.
namespace {
__attribute__((noipa, force_align_arg_pointer)) int PeekBody(void* session, void* destination, int limit, const void* tagCell) {
    return DatagramSessionControl::Borrow(session).Peek(destination, limit, tagCell);
}
__attribute__((noipa, force_align_arg_pointer)) int OpenPassiveBody(void* session, const char* text, void* portCell) {
    return DatagramSessionControl::Borrow(session).OpenPassive(text, portCell);
}
__attribute__((noipa, force_align_arg_pointer)) int OpenActiveBody(void* session, const char* text, void* portCell) {
    return DatagramSessionControl::Borrow(session).OpenActive(text, portCell);
}
}
__attribute__((naked)) int ReadEntry_84f6d0(void*, void*, int, unsigned*) {
    __asm__ volatile("lea 0x10(%%esp), %%ecx\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push 0x10(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push 0x10(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push 0x10(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "mov %0, %%eax\n\t"
                     "call *%%eax\n\t"
                     "lea 0x10(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
                     "ret" :: "i"(&PeekBody));
    __builtin_unreachable();
}
__attribute__((naked)) int OpenListenSocket_84f780(void*, const char*) {
    __asm__ volatile("lea 0x4(%%esp), %%ecx\n\t"
                     "mov 0x4(%%esp), %%edx\n\t"
                     "mov 0x8(%%esp), %%eax\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "mov %0, %%eax\n\t"
                     "call *%%eax\n\t"
                     "lea 0xc(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                     "ret" :: "i"(&OpenPassiveBody));
    __builtin_unreachable();
}
__attribute__((naked)) int OpenSessionSocket_84f930(void*, const char*) {
    __asm__ volatile("lea 0x4(%%esp), %%ecx\n\t"
                     "mov 0x4(%%esp), %%edx\n\t"
                     "mov 0x8(%%esp), %%eax\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "mov %0, %%eax\n\t"
                     "call *%%eax\n\t"
                     "lea 0xc(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                     "ret" :: "i"(&OpenActiveBody));
    __builtin_unreachable();
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0084ed50, nfs::net::SendControl_84ed50);
NFS_DIAGNOSTIC_CODE(0x0084ed50, nfs::net::SendControl_84ed50);
NFS_BIND_CODE(0x0084edc0, nfs::net::KeepAlive_84edc0);
NFS_DIAGNOSTIC_CODE(0x0084edc0, nfs::net::KeepAlive_84edc0);
NFS_BIND_CODE(0x0084ee80, nfs::net::Control_84ee80);
NFS_DIAGNOSTIC_CODE(0x0084ee80, nfs::net::Control_84ee80);
NFS_BIND_CODE(0x0084ec30, nfs::net::TakePeer_84ec30);
NFS_DIAGNOSTIC_CODE(0x0084ec30, nfs::net::TakePeer_84ec30);
NFS_BIND_CODE(0x0084ecc0, nfs::net::Reset_84ecc0);
NFS_DIAGNOSTIC_CODE(0x0084ecc0, nfs::net::Reset_84ecc0);
NFS_BIND_CODE(0x0084ed00, nfs::net::Send_84ed00);
NFS_DIAGNOSTIC_CODE(0x0084ed00, nfs::net::Send_84ed00);
NFS_BIND_CODE(0x0084f0a0, nfs::net::Idle_84f0a0);
NFS_DIAGNOSTIC_CODE(0x0084f0a0, nfs::net::Idle_84f0a0);
NFS_BIND_CODE(0x0084f290, nfs::net::SayGoodbye_84f290);
NFS_DIAGNOSTIC_CODE(0x0084f290, nfs::net::SayGoodbye_84f290);
NFS_BIND_CODE(0x0084f5d0, nfs::net::Send_84f5d0);
NFS_DIAGNOSTIC_CODE(0x0084f5d0, nfs::net::Send_84f5d0);
NFS_BIND_CODE(0x0084ef70, nfs::net::Accept_84ef70);
NFS_DIAGNOSTIC_CODE(0x0084ef70, nfs::net::Accept_84ef70);
NFS_BIND_CODE(0x0084f0e0, nfs::net::Receive_84f0e0);
NFS_DIAGNOSTIC_CODE(0x0084f0e0, nfs::net::Receive_84f0e0);
NFS_BIND_CODE(0x0084f2c0, nfs::net::Poll_84f2c0);
NFS_DIAGNOSTIC_CODE(0x0084f2c0, nfs::net::Poll_84f2c0);
NFS_BIND_CODE(0x0084f240, nfs::net::Resend_84f240);
NFS_DIAGNOSTIC_CODE(0x0084f240, nfs::net::Resend_84f240);
NFS_BIND_CODE(0x0084f460, nfs::net::Close_84f460);
NFS_DIAGNOSTIC_CODE(0x0084f460, nfs::net::Close_84f460);
NFS_BIND_CODE(0x0084f3f0, nfs::net::Advance_84f3f0);
NFS_DIAGNOSTIC_CODE(0x0084f3f0, nfs::net::Advance_84f3f0);
NFS_BIND_CODE(0x0084f3c0, nfs::net::PumpIfFree_84f3c0);
NFS_DIAGNOSTIC_CODE(0x0084f3c0, nfs::net::PumpIfFree_84f3c0);
NFS_BIND_CODE(0x0084fad0, nfs::net::Create_84fad0);
NFS_DIAGNOSTIC_CODE(0x0084fad0, nfs::net::Create_84fad0);
NFS_BIND_CODE(0x0084f4e0, nfs::net::SetField_84f4e0);
NFS_DIAGNOSTIC_CODE(0x0084f4e0, nfs::net::SetField_84f4e0);
NFS_BIND_CODE(0x0084f500, nfs::net::Unsupported_84f500);
NFS_DIAGNOSTIC_CODE(0x0084f500, nfs::net::Unsupported_84f500);
NFS_BIND_CODE(0x0084f510, nfs::net::Nothing_84f510);
NFS_DIAGNOSTIC_CODE(0x0084f510, nfs::net::Nothing_84f510);
NFS_BIND_CODE(0x0084f520, nfs::net::Disconnect_84f520);
NFS_DIAGNOSTIC_CODE(0x0084f520, nfs::net::Disconnect_84f520);
NFS_BIND_CODE(0x0084f550, nfs::net::Disconnect_84f550);
NFS_DIAGNOSTIC_CODE(0x0084f550, nfs::net::Disconnect_84f550);
NFS_BIND_CODE(0x0084f580, nfs::net::MapState_84f580);
NFS_DIAGNOSTIC_CODE(0x0084f580, nfs::net::MapState_84f580);
NFS_BIND_CODE(0x0084f5c0, nfs::net::Tick_84f5c0);
NFS_DIAGNOSTIC_CODE(0x0084f5c0, nfs::net::Tick_84f5c0);
NFS_BIND_CODE(0x0084f6d0, nfs::net::ReadEntry_84f6d0);
NFS_DIAGNOSTIC_CODE(0x0084f6d0, nfs::net::ReadEntry_84f6d0);
NFS_BIND_CODE(0x0084f730, nfs::net::ReadEntryThenAdvance_84f730);
NFS_DIAGNOSTIC_CODE(0x0084f730, nfs::net::ReadEntryThenAdvance_84f730);
NFS_BIND_CODE(0x0084f780, nfs::net::OpenListenSocket_84f780);
NFS_DIAGNOSTIC_CODE(0x0084f780, nfs::net::OpenListenSocket_84f780);
NFS_BIND_CODE(0x0084f930, nfs::net::OpenSessionSocket_84f930);
NFS_DIAGNOSTIC_CODE(0x0084f930, nfs::net::OpenSessionSocket_84f930);
