#include "game/audio/speech/speech_eventhistory.h"
#include "game/attrib/instances/attrib.h"
#include "core/original.h"

namespace nfs::audio {
namespace {
constexpr unsigned kEventClassKey = 0xc593dd47u;

// Existing 12-byte sorted-record boundaries. Both receive the full native packet.
using UpperBound = Speech_EventHistory::Entry*(
    Speech_EventHistory::Entry* begin, Speech_EventHistory::Entry* end,
    const Speech_EventHistory::Entry* probe, unsigned predicate);
using Insert = void NFS_THISCALL(
    Speech_EventHistory* self, Speech_EventHistory::Entry* where,
    unsigned count, const Speech_EventHistory::Entry* const* value);
} // namespace

void Speech_EventHistory::InsertInitialEntry(const Entry& entry) {
    // 4CB36D reads the base before 4CB374 reads count. Keep 32-bit span wrapping.
    Entry* const begin = entries;
    const unsigned span = count * 12u;
    Entry* const end = reinterpret_cast<Entry*>(reinterpret_cast<unsigned>(begin) + span);
    const Entry* const value = &entry;
    Entry* const where = CodeAt<UpperBound>(0x004c7140u)(begin, end, &entry, 0u);
    CodeAt<Insert>(0x004c1020u)(this, where, 1u, &value);
}

void Speech_EventHistory::InitializeFromCollections() {
    void* const described = attrib::DatabaseFindClass(
        attrib::CurrentDatabase(), kEventClassKey);
    unsigned key = attrib::ClassFirstCollectionKey(described);
    while (key != 0u) {
        Entry entry{0x108u, {0u, 0u, 0u}};
        attrib::CollectionHandle handle;
        attrib::HandleInit(
            &handle, attrib::FindCollection(kEventClassKey, key), 0u, nullptr);

        void* base = reinterpret_cast<void*>(handle.base);
        if (base == nullptr) {
            base = attrib::DefaultValuePtr(0x1cu);
            handle.base = reinterpret_cast<unsigned>(base);
        }
        // The event identifier in the collection precedes all vector-prefix reads.
        entry.key = *reinterpret_cast<const volatile unsigned*>(
            static_cast<const unsigned char*>(base) + 4u);
        InsertInitialEntry(entry);

        // Native 4CB3A7 advances the held class before 4CB3BA releases this handle.
        key = attrib::ClassNextCollectionKey(described, key);
        attrib::HandleRelease(&handle);
    }
    ResetUsage();
}

} // namespace nfs::audio
