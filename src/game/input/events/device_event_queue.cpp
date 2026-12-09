#include "game/array/element_lifetime.h"
#include "game/input/library/input_device_vtables.h"
#include "game/input/events/device_event_queue.h"
#include "game/input/library/input_library_memory.h"

#include <bit>

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {

DeviceEventRecord* RecordAt(DeviceEventRecord* first, unsigned byteOffset) {
    return reinterpret_cast<DeviceEventRecord*>(
        reinterpret_cast<unsigned>(first) + byteOffset);
}

// The native strided helper discards callback EAX; the record initializer
// only publishes its event fields and has no return value to preserve.
void NFS_THISCALL InitializeRecord(void* record) {
    static_cast<DeviceEventRecord*>(record)->Initialize();
}

}  // namespace

void DeviceEventQueue::Initialize(unsigned capacity) {
    auto* const fields = static_cast<volatile DeviceEventQueue*>(this);
    const unsigned bytes = capacity * 0x28u + 4u;
    fields->vtable = InputDeviceVtableAddress(InputDeviceTable::DeviceEventQueue);
    fields->count = capacity;
    void* const block = InputLibraryMemory::AllocateArray(bytes);
    DeviceEventRecord* first = nullptr;
    if (block != nullptr) {
        first = reinterpret_cast<DeviceEventRecord*>(
            reinterpret_cast<unsigned>(block) + 4u);
        *static_cast<volatile unsigned*>(block) = capacity;
        ::nfs::array::ForEachStridedElement(
            first, 0x28u, std::bit_cast<int>(capacity), InitializeRecord);
    }
    fields->records = first;
    fields->read = first;
    fields->write = first;

    const unsigned last = fields->count - 1u;
    if (std::bit_cast<int>(last) > 0) {
        unsigned offset = 0;
        for (unsigned left = last; left != 0; --left) {
            DeviceEventRecord* const record = RecordAt(fields->records, offset);
            offset += 0x28u;
            static_cast<volatile DeviceEventRecord*>(record)->next =
                RecordAt(record, 0x28u);
        }
    }
    DeviceEventRecord* const head = fields->records;
    static_cast<volatile DeviceEventRecord*>(RecordAt(head, last * 0x28u))->next =
        head;
}

void DeviceEventQueue::Destroy() {
    auto* const fields = static_cast<volatile DeviceEventQueue*>(this);
    DeviceEventRecord* const owned = fields->records;
    fields->vtable = InputDeviceVtableAddress(InputDeviceTable::DeviceEventQueue);
    if (owned != nullptr) {
        owned->DeleteStorage(3);
    }
    fields->count = 0;
}

void* DeviceEventQueue::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        InputLibraryMemory::FreeSized(this, 0x14u);
    }
    return this;
}

DeviceEventRecord* DeviceEventQueue::DiscardPending() {
    auto* const fields = static_cast<volatile DeviceEventQueue*>(this);
    DeviceEventRecord* const end = fields->write;
    fields->read = end;
    return end;
}

DeviceEvent* DeviceEventQueue::Next() {
    auto* const fields = static_cast<volatile DeviceEventQueue*>(this);
    DeviceEventRecord* const current = fields->read;
    if (fields->write == current) {
        return nullptr;
    }
    fields->read = static_cast<volatile DeviceEventRecord*>(current)->next;
    return reinterpret_cast<DeviceEvent*>(current);
}

int DeviceEventQueue::Post(const DeviceEvent* source) {
    auto* const fields = static_cast<volatile DeviceEventQueue*>(this);
    DeviceEventRecord* const destination = fields->write;
    destination->event.CopyPayload(source);
    DeviceEventRecord* const current = fields->write;
    DeviceEventRecord* const next =
        static_cast<volatile DeviceEventRecord*>(current)->next;
    if (next == fields->read) {
        return 1;
    }
    fields->write = next;
    return 0;
}

}  // namespace nfs::input
