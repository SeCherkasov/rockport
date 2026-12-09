#include "game/message/events/event_list_traversal.h"

#include "game/message/events/event_callback_tables.h"
#include "game/message/events/event_key_tree.h"

#include "core/original.h"
#include "game/message/original_data/objects.h"

namespace nfs::message {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// The MakeEvent reply is ignored by the existing traversal.
using MakeEvent = void*(void* payload);
}

struct EventListTraversal::Cursor {
    void* list;
    unsigned char* event;
    unsigned index;
};

// Count and stop flag are read again after each callback. The descriptor and
// its payload are borrowed from the original list, without making a copy.
void EventListTraversal::Run(void* list) {
    Cursor cursor{list, static_cast<unsigned char*>(list) + 0x10, 0};
    for (; cursor.index < At<unsigned>(cursor.list, 0);
         ++cursor.index, cursor.event += 0x10) {
        if (Global<unsigned char>(NFS_AT(bss_009203A0)) != 0) {
            break;
        }
        DispatchCurrent(cursor.event);
    }
}

// The fixed unsigned key tree selects the parallel MakeEvent callback table.
void EventListTraversal::DispatchCurrent(unsigned char* event) {
    const unsigned node = event_keys::FindSlot(At<unsigned>(event, 0));
    if (node != event_keys::NotFound) {
        const auto callback = reinterpret_cast<MakeEvent*>(
            event_callbacks::eventRecorderCallbacks.slots[node]);
        if (callback != nullptr) {
            callback(event + At<unsigned>(event, 0x8));
        }
    }
}

} // namespace nfs::message
