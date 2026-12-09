#pragma once

#include <cstddef>

namespace nfs::sim {
struct __attribute__((may_alias)) ListenerRecord {
    unsigned source;
    void* listener;
    unsigned name;
    unsigned unknown0c;
};
struct __attribute__((may_alias)) ListenerInsertArguments {
    unsigned where;
    unsigned count;
    unsigned value;
};
struct __attribute__((may_alias)) ListenerStorage {
    ListenerRecord* volatile first;
    ListenerRecord* volatile last;
    ListenerRecord* volatile end;

    void Insert(ListenerRecord* where, unsigned count, const ListenerRecord& value);
    void Reserve(unsigned capacity);

private:
    friend struct ListenerStorageEntries;
    struct Insertion;
    void InsertArguments(ListenerInsertArguments& arguments);
    void ReserveArgument(const unsigned& capacity);
};
struct __attribute__((may_alias)) SourceKeyStorage {
    unsigned* volatile first;
    unsigned* volatile last;
    unsigned* volatile end;

    void Reserve(unsigned capacity);

private:
    friend struct ListenerStorageEntries;
    void ReserveArgument(const unsigned& capacity);
};

// These views describe the original incoming cdecl words. The compatibility
// entries borrow the caller's cells; ordinary methods use their own cells.
struct __attribute__((may_alias)) ListenerFindArguments {
    void** result;
    ListenerRecord* first;
    ListenerRecord* last;
    unsigned source;
    unsigned listener;
};
struct __attribute__((may_alias)) ListenerCompactArguments {
    void** result;
    ListenerRecord* first;
    ListenerRecord* last;
    ListenerRecord* output;
    unsigned source;
    unsigned listener;
};
struct __attribute__((may_alias)) ListenerBoundArguments {
    void** result;
    void* first;
    void* last;
    const unsigned* key;
};

class ListenerRecordRange {
public:
    ListenerRecordRange(ListenerRecord* first, ListenerRecord* last)
        : first_(first), last_(last) {}
    ListenerRecord* Find(unsigned source, unsigned listener) const;
    ListenerRecord* Remove(unsigned source, unsigned listener) const;
    ListenerRecord* LowerSource(const unsigned& source) const;
    ListenerRecord* UpperSource(const unsigned& source) const;
    ListenerRecord* Compact(ListenerRecord* output, unsigned source,
                            unsigned listener) const;

    static unsigned* LowerKey(unsigned* first, unsigned* last,
                              const unsigned& source);
    __attribute__((force_align_arg_pointer, noipa))
    static void* FindArguments(const ListenerFindArguments& arguments);
    __attribute__((force_align_arg_pointer, noipa))
    static void* RemoveArguments(ListenerFindArguments& arguments);
    static void* CompactArguments(const ListenerCompactArguments& arguments);
    static void* LowerSourceArguments(const ListenerBoundArguments& arguments);
    static void* UpperSourceArguments(const ListenerBoundArguments& arguments);
    static void* LowerKeyArguments(const ListenerBoundArguments& arguments);

private:
    ListenerRecord* first_;
    ListenerRecord* last_;
};
static_assert(sizeof(ListenerRecord) == 16);
static_assert(offsetof(ListenerRecord, listener) == 4);
static_assert(offsetof(ListenerRecord, name) == 8);
static_assert(offsetof(ListenerRecord, unknown0c) == 12);
static_assert(sizeof(ListenerStorage) == 12);
static_assert(sizeof(ListenerInsertArguments) == 12);
static_assert(sizeof(SourceKeyStorage) == 12);
static_assert(sizeof(ListenerFindArguments) == 20);
static_assert(sizeof(ListenerCompactArguments) == 24);
static_assert(sizeof(ListenerBoundArguments) == 16);
}  // namespace nfs::sim
