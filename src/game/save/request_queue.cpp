#include "game/save/requests.h"
#include "game/save/storage_consumers.h"

#include <new>
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/save/realmciface_memcardinterfaceimpl.h"

namespace nfs::save {
namespace {
template<class T> volatile T& QueueCell(T& value) {
    return value;
}

struct MonitorListener;
struct __attribute__((may_alias)) MonitorListenerTable {
    unsigned unknown00[17];
    using Notify = void NFS_THISCALL(MonitorListener*, unsigned, unsigned);
    Notify* notify;
};
struct __attribute__((may_alias)) MonitorListener {
    MonitorListenerTable* table;
};
static_assert(offsetof(MonitorListenerTable, notify) == 0x44);
static_assert(offsetof(SaveRequestQueue, listener) == 4);
}  // namespace

SaveRequest* SaveRequestQueue::RequestAt(unsigned index) {
    return OpaqueAt<SaveRequest>(reinterpret_cast<unsigned>(this) + 8u + index * 0x54u);
}
unsigned& SaveRequestQueue::KindAt(unsigned index) {
    return *OpaqueAt<unsigned>(reinterpret_cast<unsigned>(this) + 8u + index * 0x54u);
}

void SaveRequestResult::Reset() {
    unk_00 = 0xffffffffu;
    status = 0xffffffffu;
    unk_08 = 0;
    unk_0c = 0;
    unk_10 = 0;
    unk_14 = 0;
    unk_15 = 0;
}

SaveRequestQueue* SaveRequestQueue::Construct(
    void* storage, SaveStorageBackend* owner, void* listener) {
    auto* queue = ::new (storage) SaveRequestQueue;
    queue->owner = owner;
    queue->listener = listener;
    queue->currentIndex = 0;
    queue->mode = 0;
    queue->activation = 0;
    queue->unk_110 = 0;
    queue->unk_111 = 0;
    queue->unk_114 = 0;
    queue->unk_118 = 0;
    // 7f3e70 tail-calls the same seven-field reset as 7f3d26.
    queue->result.Reset();
    queue->unk_134 = 0;
    queue->result.Reset();
    queue->ClearEntries();
    return queue;
}

void SaveRequestQueue::Destroy() {
    owner = nullptr;
    listener = nullptr;
    currentIndex = 0;
    mode = 0;
    activation = 0;
    unk_110 = 0;
    unk_111 = 0;
    ResetSlots();
}

SaveRequestQueue* SaveRequestQueue::Delete(unsigned flags) {
    Destroy();
    if ((flags & 1u) != 0) {
        StorageMemory::Release(this, sizeof(*this));
    }
    return this;
}

SaveFileEntry* SaveRequest::RecordAt(unsigned index) const {
    return OpaqueAt<SaveFileEntry>(payload[3] + index * 0x60u);
}

void SaveRequest::ReleaseRecords() {
    StorageMemory::Release(Records());
    payload[3] = 0;
}

void SaveRequestQueue::ResetSlots() {
    for (unsigned i = 0; i != 3; ++i) {
        SaveRequest* slot = RequestAt(i);
        if (slot->kind == 0x10u) {
            void* const block = slot->Records();
            if (block != nullptr) {
                StorageMemory::Release(block);
                slot->payload[3] = 0;
            }
        }
        slot->kind = 0;
    }
    currentIndex = 0;
}

void* SaveRequestQueue::ClearEntries() {
    requests[0].kind = 0;
    requests[1].kind = 0;
    requests[2].kind = 0;
    return &currentIndex;
}

bool SaveRequestQueue::Acknowledge(int value) {
    const int state = static_cast<int>(requests[0].payload[0]);
    if (state == 2) {
        if (value == 0) {
            requests[0].payload[0] = 0;
            return false;
        }
        return true;
    }
    if (state == 3) {
        if (value == 1) {
            requests[0].payload[0] = 1;
            return false;
        }
        return true;
    }
    return state != value;
}

unsigned* SaveRequestQueue::ResetStatus() {
    if (mode != 0x100u && mode != 2u) {
        mode = 0;
    }
    return &mode;
}

void SaveRequestQueue::ClearOperationFlags() {
    QueueCell(unk_110) = 0;
    QueueCell(unk_111) = 0;
    QueueCell(unk_114) = 0;
}

void SaveRequestQueue::SetActive(unsigned flag) {
    const unsigned previousMode = QueueCell(mode);
    QueueCell(activation) = flag;
    const auto notify = [this](unsigned value) {
        auto* const target = static_cast<MonitorListener*>(QueueCell(listener));
        const unsigned status = QueueCell(result.status);
        auto* const table = QueueCell(target->table);
        QueueCell(table->notify)(target, status, value);
    };
    if (previousMode == 0) {
        if (flag == 0) {
            notify(0);
            return;
        }
        ClearOperationFlags();
        ResetSlots();
        // Complete the cursor reset before publishing the active mode.
        asm volatile("" ::: "memory");
        QueueCell(mode) = 0x100;
        QueueCell(unk_118) = 0;
        QueueCell(requests[0].payload[0]) = 0xffffffffu;
        QueueCell(requests[0].kind) = 1;
        Dispatch();
        return;
    }
    if (previousMode != 0x100u) {
        return;
    }
    if (flag == 0) {
        owner->StopOperation();
        QueueCell(mode) = 0;
        ClearOperationFlags();
    }
    // StopOperation may replace the published activation and the listener.
    notify(QueueCell(activation));
}

unsigned SaveRequest::SetKind1(unsigned value) {
    kind = 1;
    payload[0] = value;
    return value;
}
unsigned SaveRequest::SetKind4(unsigned first, unsigned second, unsigned third) {
    payload[0] = first;
    payload[1] = second;
    kind = 4;
    payload[2] = third;
    return third;
}
unsigned SaveRequest::SetKind8(unsigned first, unsigned second, unsigned third,
                              unsigned fourth, unsigned fifth) {
    payload[0] = first;
    payload[1] = second;
    payload[2] = third;
    payload[3] = fourth;
    kind = 8;
    payload[4] = fifth;
    return fifth;
}
unsigned SaveRequest::SetKind80(unsigned first, unsigned second, unsigned third,
                               unsigned fourth, unsigned fifth) {
    payload[0] = first;
    payload[1] = second;
    payload[2] = third;
    payload[3] = fourth;
    kind = 0x80;
    payload[4] = fifth;
    return fifth;
}

}  // namespace nfs::save

namespace nfs::net {
void NFS_THISCALL ResetSlots_7f6337(void* self) {
    static_cast<save::SaveRequestQueue*>(self)->ResetSlots();
}
void NFS_THISCALL Reset_7f642b(void* self) {
    static_cast<save::SaveRequestQueue*>(self)->Destroy();
}
void* NFS_THISCALL Delete_7f59cf(void* self, unsigned flags) {
    return static_cast<save::SaveRequestQueue*>(self)->Delete(flags);
}
unsigned* NFS_THISCALL ResetStatus_7f628e(void* self) {
    return static_cast<save::SaveRequestQueue*>(self)->ResetStatus();
}
void* NFS_THISCALL ClearEntries_7f6376(void* self) {
    return static_cast<save::SaveRequestQueue*>(self)->ClearEntries();
}
unsigned NFS_THISCALL Kind1_7f6245(void* self, unsigned value) {
    return static_cast<save::SaveRequest*>(self)->SetKind1(value);
}
unsigned NFS_THISCALL Kind4_7f61d0(void* self, unsigned a, unsigned b, unsigned c) {
    return static_cast<save::SaveRequest*>(self)->SetKind4(a, b, c);
}
template <unsigned Kind>
unsigned NFS_THISCALL Kind5_7f61ef(void* self, unsigned a, unsigned b, unsigned c,
                                 unsigned d, unsigned e) {
    if constexpr (Kind == 8) {
        return static_cast<save::SaveRequest*>(self)->SetKind8(a, b, c, d, e);
    } else {
        return static_cast<save::SaveRequest*>(self)->SetKind80(a, b, c, d, e);
    }
}
}  // namespace nfs::net
namespace nfs::sweep53 {
bool NFS_THISCALL Acknowledge_7f6386(void* self, int value) {
    return static_cast<save::SaveRequestQueue*>(self)->Acknowledge(value);
}
void* NFS_THISCALL MakeStream_7f63c2(void* self, void* owner, void* listener) {
    return save::SaveRequestQueue::Construct(
        self, static_cast<net::RealmcIface_MemcardInterfaceImpl*>(owner), listener);
}
}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f63c2, nfs::sweep53::MakeStream_7f63c2);
NFS_DIAGNOSTIC_CODE(0x007f63c2, nfs::sweep53::MakeStream_7f63c2);
NFS_BIND_CODE(0x007f6337, nfs::net::ResetSlots_7f6337);
NFS_DIAGNOSTIC_CODE(0x007f6337, nfs::net::ResetSlots_7f6337);
NFS_BIND_CODE(0x007f642b, nfs::net::Reset_7f642b);
NFS_DIAGNOSTIC_CODE(0x007f642b, nfs::net::Reset_7f642b);
NFS_BIND_CODE(0x007f59cf, nfs::net::Delete_7f59cf);
NFS_DIAGNOSTIC_CODE(0x007f59cf, nfs::net::Delete_7f59cf);
NFS_BIND_CODE(0x007f6386, nfs::sweep53::Acknowledge_7f6386);
NFS_DIAGNOSTIC_CODE(0x007f6386, nfs::sweep53::Acknowledge_7f6386);
NFS_BIND_CODE(0x007f628e, nfs::net::ResetStatus_7f628e);
NFS_DIAGNOSTIC_CODE(0x007f628e, nfs::net::ResetStatus_7f628e);
NFS_BIND_CODE(0x007f6376, nfs::net::ClearEntries_7f6376);
NFS_DIAGNOSTIC_CODE(0x007f6376, nfs::net::ClearEntries_7f6376);
NFS_BIND_CODE(0x007f6245, nfs::net::Kind1_7f6245);
NFS_DIAGNOSTIC_CODE(0x007f6245, nfs::net::Kind1_7f6245);
NFS_BIND_CODE(0x007f61d0, nfs::net::Kind4_7f61d0);
NFS_DIAGNOSTIC_CODE(0x007f61d0, nfs::net::Kind4_7f61d0);
NFS_BIND_CODE(0x007f61ef, nfs::net::Kind5_7f61ef<8u>);
NFS_DIAGNOSTIC_CODE(0x007f61ef, nfs::net::Kind5_7f61ef<8u>);
NFS_BIND_CODE(0x007f6258, nfs::net::Kind5_7f61ef<0x80u>);
NFS_DIAGNOSTIC_CODE(0x007f6258, nfs::net::Kind5_7f61ef<0x80u>);
