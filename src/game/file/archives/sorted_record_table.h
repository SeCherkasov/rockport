#pragma once
#include "core/original.h"

namespace nfs::file {
// A borrowed sorted record span with an unsigned DWORD key inside each record.
class SortedRecordTable {
public:
    SortedRecordTable(void* records, int count, unsigned keyOffset, unsigned stride)
        : records_(reinterpret_cast<unsigned>(records)), count_(count),
          keyOffset_(keyOffset), stride_(stride) {}
    void* FindFirst(unsigned key) const;
    static void* FindFirst(unsigned key, void* records, int count,
                           unsigned keyOffset, unsigned stride);
    static void* FindIncoming(const volatile unsigned* homes);
private:
    void* FindValidated(const volatile unsigned& key,
                        const volatile unsigned& records) const;
    unsigned records_;
    int count_;
    unsigned keyOffset_;
    unsigned stride_;
};
namespace sorted_record_entries {
__attribute__((naked)) void* Find(unsigned, void*, int, unsigned, unsigned)
    asm("nfs_sorted_record_find");
void* FindBody(const volatile unsigned*) asm("nfs_sorted_record_find_body");
}
}  // namespace nfs::file
