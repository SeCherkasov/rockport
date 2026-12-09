#include "game/frontend/screens/screen_layer_records.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
volatile ScreenLayerRecord& Links(ScreenLayerRecord* node) { return *node; }
}
memory::SlotPool* ScreenLayerRecords::Primary() {
    return Global<memory::SlotPool*>(NFS_AT(bss_0091CFA0));
}
memory::SlotPool* ScreenLayerRecords::Spare() {
    return Global<memory::SlotPool*>(NFS_AT(bss_0091CFA4));
}
unsigned ScreenLayerRecords::ReleaseTo(memory::SlotPool* pool, ScreenLayerRecord* record) {
    // The operation is void at the typed pool boundary. Its native residual EAX
    // is nevertheless observable through the legacy screen entries.
    return ::nfs::CodeAt<unsigned NFS_THISCALL(void*, void*)>(0x0045f2e0u)(pool, record);
}
unsigned ScreenLayerRecords::RetireEmptySpare() {
    memory::SlotPool* const spare = Spare();
    if (static_cast<volatile memory::SlotPool*>(spare)->objects.count != 0) {
        return reinterpret_cast<unsigned>(spare);
    }
    const unsigned reply = ::nfs::memory::SlotPoolManager::DestroyCurrentNative(spare);
    Global<memory::SlotPool*>(NFS_AT(bss_0091CFA4)) = nullptr;
    return reply;
}
unsigned ScreenLayerRecords::Release(ScreenLayerRecord* record) {
    if (memory::SlotPool::FindIndex(Primary(), record) >= 0) {
        return ReleaseTo(Primary(), record);
    }
    ReleaseTo(Spare(), record);
    return RetireEmptySpare();
}
void ScreenLayerRecords::Detach(ScreenLayerRecord* record) {
    ScreenLayerRecord* const previous = Links(record).previous;
    ScreenLayerRecord* const next = Links(record).next;
    Links(previous).next = next;
    Links(next).previous = previous;
}
unsigned ScreenLayerRecords::Drain(ScreenLayerRecord* head, unsigned incomingReply) {
    unsigned reply = incomingReply;
    ScreenLayerRecord* record = Links(head).next;
    while (record != head) {
        Detach(record);
        reply = Release(record);
        record = Links(head).next;
    }
    return reply;
}
}  // namespace nfs::frontend
