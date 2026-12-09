#include "game/world/original_data/world_object_slots.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/nis/nisactivity.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::init { unsigned NFS_THISCALL Index_627560(void*); }

namespace nfs::nis {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
struct __attribute__((may_alias)) HeldObject {
    unsigned unknown00;
    void* volatile interfaces;
};
struct __attribute__((may_alias)) EventTarget {
    unsigned char unknown00[0x4c];
    unsigned volatile activityIdentifier;
};
struct __attribute__((may_alias)) EventListenerTable {
    unsigned unknown00;
    using Dispatch = unsigned char NFS_THISCALL(void*, void*, void*);
    Dispatch* volatile dispatch;
};
struct __attribute__((may_alias)) EventListener {
    const EventListenerTable* volatile table;
};
struct __attribute__((may_alias)) CarReadinessTable {
    unsigned unknown00[2];
    using Query = unsigned char NFS_THISCALL(void*);
    Query* volatile ready;
};
struct __attribute__((may_alias)) CarReadiness {
    const CarReadinessTable* volatile table;
};
static_assert(offsetof(HeldObject, interfaces) == 4);
static_assert(offsetof(EventTarget, activityIdentifier) == 0x4c);
static_assert(offsetof(EventListenerTable, dispatch) == 4);
static_assert(offsetof(CarReadinessTable, ready) == 8);
using EventKey = unsigned NFS_THISCALL(void*);
using FindInterface = void* NFS_THISCALL(void*, const void*);

void* FindIn(void* object, unsigned key) {
    void* const interfaces = static_cast<HeldObject*>(object)->interfaces;
    return CodeAt<FindInterface>(0x005d59f0u)(interfaces, reinterpret_cast<const void*>(key));
}
}  // namespace

unsigned char NISActivity::DispatchEvent(void* event, void* target) {
    unsigned eventWord = reinterpret_cast<unsigned>(event);
    return DispatchEventArguments(eventWord, target);
}
unsigned char NISActivity::DispatchEventArguments(volatile unsigned& eventWord,
                                                 void* const volatile& targetWord) {
    void* const event = reinterpret_cast<void*>(eventWord);
    // Native retains event separately while Find observes its incoming cell as key.
    eventWord = Named<EventKey>(&init::Index_627560)(event);
    unsigned foundWord;
    cars.Find(&foundWord, &eventWord);
    auto* const found = reinterpret_cast<NISCarNode*>(foundWord);
    if (found != cars.head) {
        void* const held = found->cell->held;
        if (held == nullptr) return 0;
        auto* const listener = static_cast<EventListener*>(FindIn(held, CodeAddress(0x00668440u)));
        if (listener == nullptr) return 0;
        void* const target = targetWord;
        const EventListenerTable* const table = listener->table;
        // Relay the callback's AL without imposing a full-word boolean contract.
        return table->dispatch(listener, event, target);
    }
    if (Named<EventKey>(&init::Index_627560)(event) != 0x8da18577u) return 0;
    const unsigned identifier = activity.activityInterface.identifier;
    auto* const target = static_cast<EventTarget*>(targetWord);
    target->activityIdentifier = identifier;
    return 1;
}

bool NISActivity::AreCarsReady() {
    if (NFS_OBJ(carLoaderStorage, .field_14) != 0u) return false;
    NISCarNode* const initialHead = cars.head;
    NISCarNode* node = initialHead->left;
    if (node == initialHead) return true;
    do {
        NISCarCell* const cell = node->cell;
        if (cell != nullptr) {
            void* const held = cell->held;
            if (held != nullptr) {
                auto* const face = static_cast<CarReadiness*>(FindIn(held, CodeAddress(0x00404ff0u)));
                if (face != nullptr && face->table->ready(face) == 0) return false;
            }
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&node)->Next(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    } while (node != cars.head);
    return true;
}
}  // namespace nfs::nis
