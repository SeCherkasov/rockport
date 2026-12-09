#include "game/message/events/chunk_handlers.h"

#include "game/message/events/event_callback_tables.h"
#include "game/message/events/event_key_tree.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/hash/pointer_table.h"

namespace nfs::message::chunk_handlers {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// The original singleton tree contains only the root key at 0x008A569C.
constexpr unsigned kSingletonEventKey = 0xbf50744eu;

event_callbacks::CallbackAddress FindEventCallback(
    unsigned id,
    const event_callbacks::CallbackAddress (&slots)[event_callbacks::Count]) {
    const unsigned index = event_keys::FindSlot(id);
    return index != event_keys::NotFound ? slots[index] : nullptr;
}

}  // namespace

// 0x006337E0. The same lookup, then the handler is called with five arguments
// forwarded from our own frame. Nothing found leaves al zero.
unsigned char DispatchFive(unsigned id, unsigned a1, unsigned a2,
                           unsigned a3, unsigned a4, unsigned a5) {
    if (id != kSingletonEventKey) {
        return 0;
    }
    const auto handler = reinterpret_cast<FiveWordHandler*>(
        event_callbacks::SingletonAt(event_callbacks::Singleton::Filter));
    return handler(a1, a2, a3, a4, a5);
}

// 0x006338D0. As above with no extra argument; a third table, 0x008F66DC.
void DispatchItem(void* item) {
    if (At<unsigned>(item, 0) != kSingletonEventKey) {
        return;
    }
    const auto handler = reinterpret_cast<ItemHandler*>(
        event_callbacks::SingletonAt(event_callbacks::Singleton::Item));
    handler(item);
}

// 0x00633FC0. Entry number `index` of a list whose count is its first word and
// whose records start at +0x10 with a stride of 16; the record names an event
// id at +0, and the argument handed to the handler is the record displaced by
// its own +8. A null slot in the handler table is a legal "nothing to do".
void DispatchListEntry(void* list, unsigned index) {
    unsigned char* entry = static_cast<unsigned char*>(list) + 0x10;
    const unsigned count = At<unsigned>(list, 0);
    unsigned position = 0;
    if (count == 0) {
        return;
    }
    while (position != index) {
        entry += 0x10;
        ++position;
        if (position >= count) {
            return;
        }
    }
    const unsigned slot = event_keys::FindSlot(At<unsigned>(entry, 0));
    if (slot == event_keys::NotFound) {
        return;
    }
    const auto handler = reinterpret_cast<ItemHandler*>(
        event_callbacks::eventRecorderCallbacks.slots[slot]);
    if (handler == nullptr) {
        return;
    }
    handler(entry + At<unsigned>(entry, 8));
}
ItemHandler* FindRecorder(unsigned id) {
    return reinterpret_cast<ItemHandler*>(FindEventCallback(
        id, event_callbacks::eventRecorderCallbacks.slots));
}

void* FindScriptProcedure(unsigned id) {
    return reinterpret_cast<void*>(FindEventCallback(
        id, event_callbacks::eventScriptCallbacks.slots));
}

FilterHandler* FindFilter(unsigned id) {
    if (id != kSingletonEventKey) return nullptr;
    return reinterpret_cast<FilterHandler*>(
        event_callbacks::SingletonAt(event_callbacks::Singleton::Filter));
}

LoadHandler* FindLoader(unsigned id) {
    return reinterpret_cast<LoadHandler*>(FindEventCallback(
        id, event_callbacks::eventLoaderCallbacks.slots));
}

void DispatchRecord(void* item, unsigned argument) {
    if (At<unsigned>(item, 0) != kSingletonEventKey) return;
    using RecordHandler = void (*)(void*, unsigned);
    const auto handler = reinterpret_cast<RecordHandler>(
        event_callbacks::SingletonAt(event_callbacks::Singleton::Record));
    handler(item, argument);
}

}  // namespace nfs::message::chunk_handlers
namespace nfs::hash {
void* NFS_THISCALL FindPointerValue(void* self, unsigned key, unsigned tag) {
    return static_cast<PointerTable*>(self)->Find(key, tag);
}
}  // namespace nfs::hash
NFS_BIND_CODE(0x00633720, nfs::message::chunk_handlers::FindRecorder);
NFS_DIAGNOSTIC_CODE(0x00633720, nfs::message::chunk_handlers::FindRecorder);
NFS_BIND_CODE(0x00633760, nfs::message::chunk_handlers::FindLoader);
NFS_DIAGNOSTIC_CODE(0x00633760, nfs::message::chunk_handlers::FindLoader);
NFS_BIND_CODE(0x006337a0, nfs::message::chunk_handlers::FindScriptProcedure);
NFS_DIAGNOSTIC_CODE(0x006337a0, nfs::message::chunk_handlers::FindScriptProcedure);
NFS_BIND_CODE(0x00633840, nfs::message::chunk_handlers::FindFilter);
NFS_DIAGNOSTIC_CODE(0x00633840, nfs::message::chunk_handlers::FindFilter);
NFS_BIND_CODE(0x006337e0, nfs::message::chunk_handlers::DispatchFive);
NFS_DIAGNOSTIC_CODE(0x006337e0, nfs::message::chunk_handlers::DispatchFive);
NFS_BIND_CODE(0x00633880, nfs::message::chunk_handlers::DispatchRecord);
NFS_DIAGNOSTIC_CODE(0x00633880, nfs::message::chunk_handlers::DispatchRecord);
NFS_BIND_CODE(0x006338d0, nfs::message::chunk_handlers::DispatchItem);
NFS_DIAGNOSTIC_CODE(0x006338d0, nfs::message::chunk_handlers::DispatchItem);
NFS_BIND_CODE(0x00633fc0, nfs::message::chunk_handlers::DispatchListEntry);
NFS_DIAGNOSTIC_CODE(0x00633fc0, nfs::message::chunk_handlers::DispatchListEntry);
NFS_BIND_CODE(0x0065eb40, nfs::hash::FindPointerValue);
NFS_DIAGNOSTIC_CODE(0x0065eb40, nfs::hash::FindPointerValue);
NFS_BIND_CODE(0x0065faa0, nfs::hash::FindPointerValue);
NFS_DIAGNOSTIC_CODE(0x0065faa0, nfs::hash::FindPointerValue);
