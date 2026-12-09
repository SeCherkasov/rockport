#pragma once

#include "core/original.h"
#include "game/hash/pointer_table.h"
#include "game/stl/trees/tree.h"

namespace nfs::message {

class ObserverList;

// The index is shared with existing message records. Keep its representation
// until those records have moved to the same interface.
struct alignas(8) ObserverHandlerRecord {
    unsigned key;
    unsigned unk_04;
    unsigned eventLow;
    unsigned eventHigh;
    ObserverList* listeners;
    unsigned unk_14;
};
static_assert(sizeof(ObserverHandlerRecord) == 0x18);

class ObserverSlotTable {
public:
    ObserverSlotTable();
    ~ObserverSlotTable();
    ObserverSlotTable(const ObserverSlotTable&) = delete;
    ObserverSlotTable& operator=(const ObserverSlotTable&) = delete;

    ObserverList* FindListeners(unsigned eventLow, unsigned eventHigh);
    void InsertListeners(unsigned eventLow, unsigned eventHigh, ObserverList* listeners);
    void PublishHandler(unsigned handler, unsigned eventLow, unsigned eventHigh,
                        ObserverList* listeners, unsigned opaqueWord = 0);
    void Unsubscribe(unsigned handler);
    void SetHandlerValue(unsigned handler, unsigned value);

private:
    hash::PointerTable listeners_;
    stl::Tree<ObserverHandlerRecord> handlers_;

    friend struct ObserverSlotTableLayout;
};
static_assert(sizeof(ObserverSlotTable) == 0x1c);

ObserverSlotTable* ObserverSlots();

namespace detail {
extern ObserverSlotTable* publishedObserverSlots __asm__("publishedObserverSlots");
}
ObserverSlotTable* CreateObserverSlotTable();
void ReleaseObserverSlotTable();
void Unsubscribe(unsigned handler);
void SetObserverHandlerValue(unsigned handler, unsigned value);
ObserverHandlerRecord* FindOrAddHandler(stl::Tree<ObserverHandlerRecord>* index,
                                      unsigned handler);

}  // namespace nfs::message
