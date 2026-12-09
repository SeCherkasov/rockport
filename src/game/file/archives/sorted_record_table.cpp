#include "game/file/archives/sorted_record_table.h"
#include "core/hook.h"

namespace nfs::file {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned KeyAt(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
}
void* SortedRecordTable::FindValidated(const volatile unsigned& key,
                                      const volatile unsigned& records) const {
    int low = 0;
    int high = count_ - 1;
    while (low <= high) {
        // 4FB238..244: wrapped signed sum, divided toward zero.
        const int sum = static_cast<int>(static_cast<unsigned>(low) +
                                         static_cast<unsigned>(high));
        const unsigned base = records;
        int middle = sum / 2;
        unsigned record = base + static_cast<unsigned>(middle) * stride_;
        const unsigned found = KeyAt(record + keyOffset_);
        if (key < found) {
            high = static_cast<int>(static_cast<unsigned>(middle) - 1u);
            continue;
        }
        // 4FB25B reloads original S4 after the first comparison.
        const unsigned heldKey = key;
        if (heldKey <= found) {
            if (middle <= 0) return reinterpret_cast<void*>(record);
            unsigned previousKey = record - stride_ + keyOffset_;
            do {
                if (KeyAt(previousKey) != heldKey) break;
                record -= stride_;
                previousKey -= stride_;
                --middle;
            } while (middle > 0);
            return reinterpret_cast<void*>(record);
        }
        low = static_cast<int>(static_cast<unsigned>(middle) + 1u);
    }
    return nullptr;
}
void* SortedRecordTable::FindFirst(unsigned key) const {
    if (records_ == 0 || count_ <= 0 || keyOffset_ + 4u > stride_) return nullptr;
    return FindValidated(key, records_);
}
void* SortedRecordTable::FindFirst(unsigned key, void* records, int count,
                                  unsigned keyOffset, unsigned stride) {
    return SortedRecordTable(records, count, keyOffset, stride).FindFirst(key);
}
void* SortedRecordTable::FindIncoming(const volatile unsigned* homes) {
    // 4FB210..230: rejected spans do not read later incoming cells.
    const unsigned records = homes[1];
    if (records == 0) return nullptr;
    const int count = static_cast<int>(homes[2]);
    if (count <= 0) return nullptr;
    const unsigned keyOffset = homes[3];
    const unsigned stride = homes[4];
    if (keyOffset + 4u > stride) return nullptr;
    return SortedRecordTable(reinterpret_cast<void*>(records), count, keyOffset,
                             stride).FindValidated(homes[0], homes[1]);
}
namespace sorted_record_entries {
void* __attribute__((noipa, force_align_arg_pointer))
FindBody(const volatile unsigned* homes) {
    return SortedRecordTable::FindIncoming(homes);
}
void* Find(unsigned, void*, int, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&FindBody));
}
}
}  // namespace nfs::file
NFS_BIND_CODE(0x004fb210, nfs::file::sorted_record_entries::Find);
NFS_DIAGNOSTIC_CODE(0x004fb210, nfs::file::sorted_record_entries::Find);
