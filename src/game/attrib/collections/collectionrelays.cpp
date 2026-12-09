#include "game/attrib/collections/collection_handle.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// Short relays that step from an instance or a class to the collection or
// table behind it and hand the call over to the attrib code there.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00452970, 10 bytes. Stores the change callback in the global at
// 0x0090DCD8. Dead in the retail build. cdecl, `ret`.
void SetChangeCallback_452970(void* callback) {
    Global<void*>(NFS_AT(data_0090DCD8)) = callback;
}

// 0x00456C50 returns the first class key, starting before bucket zero.
unsigned NFS_THISCALL Database::FirstClassKey(Database* receiver) {
    return TableNextKey(&receiver->self->classes, ~0u);
}

// 0x00457440 forwards borrowed storage and its byte size to the class's
// collection table. The table preserves the native owned/borrowed flag.
void NFS_THISCALL Class::AdoptCollectionStorage(
    Class* receiver, IndexEntry* entries, unsigned sizeInBytes) {
    receiver->self->collections.Adopt(entries, sizeInBytes);
}

// 0x004575A0 takes a pointer to a key and returns the erased payload word.
unsigned NFS_THISCALL Database::EraseClassKey(Database* receiver, const unsigned* key) {
    IndexTable* const table = &receiver->self->classes;
    const unsigned index = FindIndex(table, *key);
    return table->Erase(index);
}

// 0x00459070: an absent entry has no value; a present entry requires the
// handle's base without substituting a null-handle fallback.
unsigned NFS_THISCALL EntryCursor::ValueSize(EntryCursor* cursor) {
    Entry* const entry = cursor->entry;
    if (entry == nullptr) {
        return 0u;
    }
    return EntryValueSize(entry, cursor->handle->base);
}

// 0x0045A040 selects the class queue through the database's self link.
void NFS_THISCALL Database::QueueClassForDestroy(Database* receiver, Class* object) {
    QueueForDestroy(object, &receiver->self->class_queue);
}

// 0x00456B60, 21 bytes. Grows the hash map to hold `count` when its
// live entry count at +0x08 is below it (0x004569D0, thiscall, ret 4).
// Dead in the retail build. thiscall, one stack word, `ret 4` or the callee's.
void NFS_THISCALL __attribute__((force_align_arg_pointer)) Reserve_456b60(void* self, unsigned count) {
    auto* const table = static_cast<EntryTable*>(self);
    if (table->count < count) {
        table->Reserve(count);
    }
}

// 0x00456D80, 51 bytes. Picks the collection at +0x04 when bit 0 of +0x10
// is set, else null (read through as the original does), and grows it to
// its own count at +0x08 plus the class layout's count ([[[+0x14]+0x08]
// +0x14]) plus `extra` when that sum is above +0x08 (0x004569D0). Dead in
// the retail build. thiscall, one stack word, `ret 4` or the callee's.
void NFS_THISCALL __attribute__((force_align_arg_pointer)) Reserve_456d80(void* self, unsigned extra) {
    void* collection = ::nfs::Opaque<void*>(nullptr);
    if ((At<unsigned char>(self, 0x10) & 1u) != 0) {
        collection = At<void*>(self, 0x4);
    }
    void* const layout = At<void*>(At<void*>(collection, 0x14), 0x8);
    const unsigned used = At<unsigned>(collection, 0x8);
    const unsigned wanted = At<unsigned>(layout, 0x14) + used + extra;
    if (used < wanted) {
        TableOf(static_cast<Collection*>(collection))->Reserve(wanted);
    }
}

// 0x00457420 reserves space past the class's current collection count.
// Addition wraps at the original word width; the native probe limit is forty.
void NFS_THISCALL Class::ReserveCollections(Class* receiver, unsigned extra) {
    IndexTable* const table = &receiver->self->collections;
    table->Reserve(table->count + extra, kCollectionProbeLimit);
}

// 0x004AA9A0, 13 bytes. Cleans the ref spec (0x0045A8A0, RefSpec::Clean,
// thiscall, no stack words) only when it holds something at +0x08; the
// callee tests the same word again. Dead in the retail build. thiscall, no
// stack words, `ret` or tail jump.

void NFS_THISCALL CleanIfHeld_4aa9a0(void* self) {
    if (At<void*>(self, 0x8) != nullptr) {
        static_cast<CollectionRef*>(self)->Release();
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00452970, nfs::attrib::SetChangeCallback_452970);
NFS_DIAGNOSTIC_CODE(0x00452970, nfs::attrib::SetChangeCallback_452970);
NFS_BIND_CODE(0x00456c50, nfs::attrib::Database::FirstClassKey);
NFS_DIAGNOSTIC_CODE(0x00456c50, nfs::attrib::Database::FirstClassKey);
NFS_BIND_CODE(0x00457440, nfs::attrib::Class::AdoptCollectionStorage);
NFS_DIAGNOSTIC_CODE(0x00457440, nfs::attrib::Class::AdoptCollectionStorage);
NFS_BIND_CODE(0x004575a0, nfs::attrib::Database::EraseClassKey);
NFS_DIAGNOSTIC_CODE(0x004575a0, nfs::attrib::Database::EraseClassKey);
NFS_BIND_CODE(0x00459070, nfs::attrib::EntryCursor::ValueSize);
NFS_DIAGNOSTIC_CODE(0x00459070, nfs::attrib::EntryCursor::ValueSize);
NFS_BIND_CODE(0x0045a040, nfs::attrib::Database::QueueClassForDestroy);
NFS_DIAGNOSTIC_CODE(0x0045a040, nfs::attrib::Database::QueueClassForDestroy);
NFS_BIND_CODE(0x00456b60, nfs::attrib::Reserve_456b60);
NFS_DIAGNOSTIC_CODE(0x00456b60, nfs::attrib::Reserve_456b60);
NFS_BIND_CODE(0x00456d80, nfs::attrib::Reserve_456d80);
NFS_DIAGNOSTIC_CODE(0x00456d80, nfs::attrib::Reserve_456d80);
NFS_BIND_CODE(0x00457420, nfs::attrib::Class::ReserveCollections);
NFS_DIAGNOSTIC_CODE(0x00457420, nfs::attrib::Class::ReserveCollections);
NFS_BIND_CODE(0x004aa9a0, nfs::attrib::CleanIfHeld_4aa9a0);
NFS_DIAGNOSTIC_CODE(0x004aa9a0, nfs::attrib::CleanIfHeld_4aa9a0);
