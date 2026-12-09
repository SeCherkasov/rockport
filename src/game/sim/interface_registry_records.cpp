#include "game/containers/pair_sequence.h"
#include "game/sim/interface_registry.h"
#include "core/original.h"


namespace nfs::sim {
namespace {
typedef unsigned KeyWord __attribute__((may_alias));
typedef const void* ValueWord __attribute__((may_alias));

volatile KeyWord& ActualKey(unsigned& key) {
    return *reinterpret_cast<volatile KeyWord*>(&key);
}

InterfaceRecord* Advance(InterfaceRecord* record, unsigned bytes) {
    return reinterpret_cast<InterfaceRecord*>(reinterpret_cast<unsigned>(record) + bytes);
}

// Type keys are unsigned code identities. Bounds keep the original wrapped
// byte distance before the signed count gate; no key is read from the range
// until that gate succeeds.
InterfaceRecord* Bound(InterfaceRecord* first, InterfaceRecord* last,
                       unsigned key, bool upper) {
    int count = static_cast<int>(reinterpret_cast<unsigned>(last) -
                                 reinterpret_cast<unsigned>(first)) >> 3;
    while (count > 0) {
        const int half = count / 2;
        InterfaceRecord* const middle = Advance(first, static_cast<unsigned>(half) * 8u);
        const unsigned candidate = static_cast<volatile InterfaceRecord*>(middle)->key;
        if (upper ? key >= candidate : candidate < key) {
            first = Advance(middle, sizeof(InterfaceRecord));
            count -= half + 1;
        } else count = half;
    }
    return first;
}

void CopyRecord(InterfaceRecord* destination, const InterfaceRecord* source) {
    auto& output = *static_cast<volatile InterfaceRecord*>(destination);
    const auto& input = *static_cast<const volatile InterfaceRecord*>(source);
    output.key = input.key;
    output.value = input.value;
}
}

void* InterfaceRegistry::Find(unsigned key) const {
    return FindArgument(key);
}

void* InterfaceRegistry::FindArgument(unsigned& key) const {
    const auto& storage = static_cast<const volatile InterfaceRegistry&>(*this);
    InterfaceRecord* const end = storage.last;
    InterfaceRecord* const begin = storage.first;
    const unsigned capturedKey = ActualKey(key);
    InterfaceRecord* const found = Bound(begin, end, capturedKey, false);
    ActualKey(key) = reinterpret_cast<unsigned>(found);
    InterfaceRecord* const published = reinterpret_cast<InterfaceRecord*>(ActualKey(key));
    if (published == end) return nullptr;
    const auto& entry = *static_cast<const volatile InterfaceRecord*>(published);
    return entry.key == capturedKey ? entry.value : nullptr;
}

void* InterfaceRegistry::Insert(unsigned key, const void* value) {
    return InsertArguments(key, value);
}

void* InterfaceRegistry::InsertArguments(unsigned& key, const void* const& value) {
    InterfaceRecord entry;
    auto& snapshot = static_cast<volatile InterfaceRecord&>(entry);
    const unsigned capturedKey = ActualKey(key);
    const void* const capturedValue = *reinterpret_cast<const volatile ValueWord*>(&value);
    snapshot.key = capturedKey;
    auto& storage = static_cast<volatile InterfaceRegistry&>(*this);
    InterfaceRecord* const end = storage.last;
    snapshot.value = const_cast<void*>(capturedValue);
    InterfaceRecord* const begin = storage.first;
    InterfaceRecord* const where = Bound(begin, end, capturedKey, true);
    ActualKey(key) = reinterpret_cast<unsigned>(where);
    InterfaceRecord* const published = reinterpret_cast<InterfaceRecord*>(ActualKey(key));
    // The insertion provider observes registry fields after the actual key
    // cell publication, which can alias those fields. Keep its full reply.
    return reinterpret_cast<void*>(
        ::nfs::containers::PairSequence::InsertPooled(reinterpret_cast<::nfs::containers::PairSequenceState*>(this), published, 1u, &entry));
}

void* InterfaceRegistry::Remove(const void* value) {
    return RemoveArgument(value);
}

void* InterfaceRegistry::RemoveArgument(const void*& value) {
    auto& actualValue = *reinterpret_cast<volatile ValueWord*>(&value);
    const void* const capturedValue = actualValue;
    auto& storage = static_cast<volatile InterfaceRegistry&>(*this);
    InterfaceRecord* const scanEnd = storage.last;
    InterfaceRecord* hole = storage.first;
    while (hole != scanEnd) {
        if (static_cast<volatile InterfaceRecord*>(hole)->value == capturedValue) break;
        hole = Advance(hole, sizeof(InterfaceRecord));
    }
    if (hole != scanEnd) {
        InterfaceRecord* current = Advance(hole, sizeof(InterfaceRecord));
        while (current != scanEnd) {
            if (static_cast<volatile InterfaceRecord*>(current)->value != capturedValue) {
                CopyRecord(hole, current);
                hole = Advance(hole, sizeof(InterfaceRecord));
            }
            current = Advance(current, sizeof(InterfaceRecord));
        }
    }
    // The compaction result is published into the original value cell. It
    // can alias a record or registry field, so reload it before the fresh end.
    actualValue = hole;
    InterfaceRecord* const published = reinterpret_cast<InterfaceRecord*>(
        const_cast<void*>(actualValue));
    InterfaceRecord* const end = storage.last;
    InterfaceRecord* current = Advance(published, sizeof(InterfaceRecord));
    while (current != end) {
        CopyRecord(Advance(current, 0u - sizeof(InterfaceRecord)), current);
        current = Advance(current, sizeof(InterfaceRecord));
    }
    storage.last = Advance(storage.last, 0u - sizeof(InterfaceRecord));
    return end;
}
}  // namespace nfs::sim
