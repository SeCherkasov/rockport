#include "game/net/transport/session_lock.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/sessions/datagram_session_control.h"
#include "core/fill.h"
#include "core/original.h"

namespace nfs::net {
namespace {
// The native clear is an unaligned DWORD MOV, including a borrowed record.
struct __attribute__((packed, may_alias)) RecordStamp {
    unsigned value;
};
static_assert(alignof(RecordStamp) == 1);
}

// 0x0084F3F0: clear, advance, pump under a held lock, then fresh free count.
int DatagramSessionControl::AdvanceSendWindow(void* record) volatile {
    static_cast<volatile RecordStamp*>(record)->value = 0u;
    const unsigned head = sendHead;
    const int stride = sendStride;
    const int next = static_cast<int>(head + static_cast<unsigned>(stride)) % sendRingBytes;
    void* const lock = const_cast<unsigned char*>(section);
    sendHead = static_cast<unsigned>(next);
    if (SessionLock::TryAcquire(lock) != 0) {
        Poll();
        SessionLock::Release(lock);
    }
    const unsigned freshTail = sendTail;
    const unsigned freshHead = sendHead;
    const int size = sendRingBytes;
    const int used = static_cast<int>(freshHead - freshTail + static_cast<unsigned>(size)) % size;
    return used / sendStride;
}

// 0x0084F3C0: timer cdecl3 ignores its first two words and always answers0.
int DatagramSessionControl::PumpIfFree() volatile {
    void* const lock = const_cast<unsigned char*>(section);
    if (SessionLock::TryAcquire(lock) != 0) {
        Poll();
        SessionLock::Release(lock);
    }
    return 0;
}

// 0x0084FAD0: no rollback or early return for either ring allocation failure.
void* DatagramSessionControl::Create(int payload, int slots, int records) {
    void* const block = ::nfs::memory::AllocateNetworkBlock(0x220u);
    if (block == nullptr) return nullptr;
    ZeroWordsBlock(block, 0x88u);
    volatile auto& session = Borrow(block);
    session.table[0] = reinterpret_cast<unsigned>(&Create_84fad0);
    session.table[1] = reinterpret_cast<unsigned>(&Close_84f460);
    session.table[2] = reinterpret_cast<unsigned>(&Unsupported_84f500);
    session.table[3] = reinterpret_cast<unsigned>(&Nothing_84f510);
    session.table[4] = reinterpret_cast<unsigned>(&OpenListenSocket_84f780);
    session.table[5] = reinterpret_cast<unsigned>(&Disconnect_84f520);
    session.table[6] = reinterpret_cast<unsigned>(&OpenSessionSocket_84f930);
    session.table[7] = reinterpret_cast<unsigned>(&Disconnect_84f550);
    session.table[8] = reinterpret_cast<unsigned>(&SetField_84f4e0);
    session.table[9] = reinterpret_cast<unsigned>(&MapState_84f580);
    session.table[10] = reinterpret_cast<unsigned>(&Tick_84f5c0);
    session.table[11] = reinterpret_cast<unsigned>(&Send_84f5d0);
    session.table[12] = reinterpret_cast<unsigned>(&ReadEntry_84f6d0);
    session.table[13] = reinterpret_cast<unsigned>(&ReadEntryThenAdvance_84f730);
    session.tag = 0x00505253u;
    SessionLock::Initialize(const_cast<unsigned char*>(session.section));
    const unsigned stride = (static_cast<unsigned>(payload) + 14u) & 0x7ffcu;
    const unsigned first = stride * static_cast<unsigned>(slots);
    session.receiveStride = static_cast<int>(stride);
    session.receiveRingBytes = static_cast<int>(first);
    void* const ring = ::nfs::memory::AllocateNetworkBlock(first);
    session.sendStride = static_cast<int>(stride);
    const unsigned second = stride * static_cast<unsigned>(records);
    session.receiveRecords = ring;
    session.sendRingBytes = static_cast<int>(second);
    session.sendRecords = ::nfs::memory::AllocateNetworkBlock(second);
    session.receiveReserve = slots / 8;
    session.connection = nullptr;
    session.socketMirror = nullptr;
    session.state = 0;
    session.unk_98 = 0u;
    return block;
}
}  // namespace nfs::net
