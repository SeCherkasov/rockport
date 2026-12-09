#include "game/sim/listener_storage.h"

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> T* Advance(T* pointer, unsigned bytes) {
    return reinterpret_cast<T*>(reinterpret_cast<unsigned>(pointer) + bytes);
}
int Count(const void* first, const void* last, unsigned shift) {
    return static_cast<int>(reinterpret_cast<unsigned>(last) -
                            reinterpret_cast<unsigned>(first)) >> shift;
}
// Record sources and source keys are both compared as unsigned native words.
void* Bound(void* first, void* last, const unsigned& source,
            unsigned shift, bool upper) {
    int count = Count(first, last, shift);
    if (count > 0) {
        const unsigned key = *static_cast<const volatile unsigned*>(&source);
        do {
            const int half = count >> 1;
            auto* const middle = Advance(static_cast<Word*>(first),
                                         static_cast<unsigned>(half) << shift);
            const unsigned value = *static_cast<const volatile Word*>(middle);
            if (upper ? key >= value : value < key) {
                first = Advance(middle, 1u << shift);
                count -= half + 1;
            } else count = half;
        } while (count > 0);
    }
    return first;
}
}
ListenerRecord* ListenerRecordRange::Find(unsigned source, unsigned listener) const {
    ListenerRecord* record = first_;
    while (record != last_) {
        const auto* const value = static_cast<const volatile ListenerRecord*>(record);
        if ((listener == 0 || listener == reinterpret_cast<unsigned>(value->listener)) &&
            (source == 0 || source == value->source)) break;
        record = Advance(record, sizeof(ListenerRecord));
    }
    return record;
}
ListenerRecord* ListenerRecordRange::Remove(unsigned source, unsigned listener) const {
    void* result;
    ListenerFindArguments arguments{&result, first_, last_, source, listener};
    RemoveArguments(arguments);
    return static_cast<ListenerRecord*>(result);
}
ListenerRecord* ListenerRecordRange::LowerSource(const unsigned& source) const {
    return static_cast<ListenerRecord*>(Bound(first_, last_, source, 4, false));
}
ListenerRecord* ListenerRecordRange::UpperSource(const unsigned& source) const {
    return static_cast<ListenerRecord*>(Bound(first_, last_, source, 4, true));
}
unsigned* ListenerRecordRange::LowerKey(unsigned* first, unsigned* last,
                                       const unsigned& source) {
    return static_cast<unsigned*>(Bound(first, last, source, 2, false));
}
ListenerRecord* ListenerRecordRange::Compact(ListenerRecord* output, unsigned source,
                                            unsigned listener) const {
    void* result;
    const ListenerCompactArguments arguments{&result, first_, last_, output,
                                             source, listener};
    CompactArguments(arguments);
    return static_cast<ListenerRecord*>(result);
}
void* ListenerRecordRange::FindArguments(const ListenerFindArguments& arguments) {
    const auto& cells = static_cast<const volatile ListenerFindArguments&>(arguments);
    ListenerRecord* first = cells.first;
    ListenerRecord* const last = cells.last;
    if (first != last) {
        const unsigned listener = cells.listener;
        const unsigned source = cells.source;
        first = ListenerRecordRange(first, last).Find(source, listener);
    }
    void** const result = cells.result;
    *static_cast<void* volatile*>(result) = first;
    return result;
}
void* ListenerRecordRange::RemoveArguments(ListenerFindArguments& arguments) {
    const auto& cells = static_cast<const volatile ListenerFindArguments&>(arguments);
    // 6F3CD0 captures these four words before finding the first match. Find
    // writes into the caller's original last cell, not a copied iterator.
    ListenerRecord* const first = cells.first;
    const unsigned source = cells.source;
    ListenerRecord* const last = cells.last;
    const unsigned listener = cells.listener;
    const ListenerFindArguments search{reinterpret_cast<void**>(&arguments.last),
                                        first, last, source, listener};
    auto* const foundCell = static_cast<ListenerRecord* volatile*>(FindArguments(search));
    ListenerRecord* const found = *foundCell;
    if (found == last) {
        void** const result = cells.result;
        *static_cast<void* volatile*>(result) = found;
        return result;
    }
    // Forward compaction may overwrite the original result cell. Native
    // captures the pointer before that call and returns the captured value.
    void** const result = cells.result;
    const ListenerCompactArguments compact{result, Advance(found, sizeof(ListenerRecord)),
                                            last, found, source, listener};
    CompactArguments(compact);
    return result;
}
void* ListenerRecordRange::CompactArguments(const ListenerCompactArguments& arguments) {
    const auto& cells = static_cast<const volatile ListenerCompactArguments&>(arguments);
    ListenerRecord* record = cells.first;
    ListenerRecord* output;
    if (record != cells.last) {
        output = cells.output;
        const unsigned listener = cells.listener;
        const unsigned source = cells.source;
        do {
            const auto* const value = static_cast<const volatile ListenerRecord*>(record);
            if ((listener != 0 && listener != reinterpret_cast<unsigned>(value->listener)) ||
                (source != 0 && source != value->source)) {
                auto* const target = static_cast<volatile ListenerRecord*>(output);
                target->source = value->source;
                target->listener = value->listener;
                target->name = value->name;
                const unsigned finalWord = value->unknown0c;
                output = Advance(output, sizeof(ListenerRecord));
                target->unknown0c = finalWord;
            }
            // Forward writes may alias the original end cell.
            ListenerRecord* const end = cells.last;
            record = Advance(record, sizeof(ListenerRecord));
            if (record == end) break;
        } while (true);
    } else {
        void** const result = cells.result;
        output = cells.output;
        *static_cast<void* volatile*>(result) = output;
        return result;
    }
    void** const result = cells.result;
    *static_cast<void* volatile*>(result) = output;
    return result;
}
void* ListenerRecordRange::LowerSourceArguments(const ListenerBoundArguments& arguments) {
    const auto& cells = static_cast<const volatile ListenerBoundArguments&>(arguments);
    void* const last = cells.last;
    void* const first = cells.first;
    void* found = first;
    if (Count(first, last, 4) > 0)
        found = Bound(first, last, *cells.key, 4, false);
    void** const result = cells.result;
    *static_cast<void* volatile*>(result) = found;
    return result;
}
void* ListenerRecordRange::UpperSourceArguments(const ListenerBoundArguments& arguments) {
    const auto& cells = static_cast<const volatile ListenerBoundArguments&>(arguments);
    void* const last = cells.last;
    void* const first = cells.first;
    void* found = first;
    if (Count(first, last, 4) > 0)
        found = Bound(first, last, *cells.key, 4, true);
    void** const result = cells.result;
    *static_cast<void* volatile*>(result) = found;
    return result;
}
void* ListenerRecordRange::LowerKeyArguments(const ListenerBoundArguments& arguments) {
    const auto& cells = static_cast<const volatile ListenerBoundArguments&>(arguments);
    void* const last = cells.last;
    void* const first = cells.first;
    void* found = first;
    if (Count(first, last, 2) > 0)
        found = Bound(first, last, *cells.key, 2, false);
    void** const result = cells.result;
    *static_cast<void* volatile*>(result) = found;
    return result;
}
}  // namespace nfs::sim
