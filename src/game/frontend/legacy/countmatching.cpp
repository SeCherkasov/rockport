#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"
#include "game/frontend/legacy/marker_record.h"

// CountMatching, zFe2.obj.

namespace nfs::leaf18 {
using ::nfs::frontend::FEMarkerRecord;
using ::nfs::frontend::FEMarkerRecordAt;
using ::nfs::frontend::FEMarkerRecordBytes;
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// --------------------------------------------------------------- 0x0058AE50

// Counting the twelve-byte records of the object that answer for each of the
// fifteen kinds, and giving the total back.
//
// The original runs twenty-one turns of an inner loop that does three records
// apiece, which is sixty-three records; the three blocks are the same three
// tests written out three times and are one loop here. The middle test is the
// one to read carefully: the second word must be zero, unless the kind is
// fourteen, in which case it need not be.
//
// Nothing is written; sixty-three records of twelve bytes are read.
int NFS_THISCALL CountMatching_58ae50(void* self) {
    int total = 0;
    for (int kind = 1; kind < 0x10; ++kind) {
        int found = 0;
        FEMarkerRecord* record = FEMarkerRecordAt(self, 0);
        for (int i = 0; i < 63; ++i) {
            if (static_cast<int>(record->key_0) == kind &&
                (static_cast<int>(record->key_1) == 0 || kind == 0xe) &&
                static_cast<int>(record->active) == 1) {
                ++found;
            }
            record = FEMarkerRecordBytes(record, 12u);
        }
        total += found;
    }
    return total;
}

}  // namespace nfs::leaf18

NFS_BIND_CODE(0x0058ae50, nfs::leaf18::CountMatching_58ae50);
NFS_DIAGNOSTIC_CODE(0x0058ae50, nfs::leaf18::CountMatching_58ae50);
