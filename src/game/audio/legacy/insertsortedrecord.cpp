#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// InsertSortedRecord, zSpeech.obj.

namespace nfs::sweep03 {
// 0x00707320: the record-sized twin of HeapSiftUp, 0x2c-byte records with the
// sort key at +0x24 -- the fourth argument is the record itself, passed by
// value the way the original's caller pushed it on the stack.
struct Record44 {
    unsigned char bytes[0x2c];
};
void InsertSortedRecord(unsigned char* base, int count, int bound, Record44 value) {
    int mid = (count - 1) / 2;
    int hole = count;
    unsigned key = *reinterpret_cast<unsigned*>(value.bytes + 0x24);
    if (bound < count) {
        for (;;) {
            unsigned char* elem = base + static_cast<unsigned>(mid) * 0x2c;
            if (*reinterpret_cast<unsigned*>(elem + 0x24) >= key) {
                break;
            }
            unsigned char* dst = base + static_cast<unsigned>(hole) * 0x2c;
            __builtin_memcpy(dst, elem, 0x2c);
            hole = mid;
            mid = (hole - 1) / 2;
            if (!(bound < hole)) {
                break;
            }
        }
    }
    unsigned char* dst = base + static_cast<unsigned>(hole) * 0x2c;
    __builtin_memcpy(dst, value.bytes, 0x2c);
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00707320, nfs::sweep03::InsertSortedRecord);
NFS_DIAGNOSTIC_CODE(0x00707320, nfs::sweep03::InsertSortedRecord);
