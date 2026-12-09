#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// RollTriple, zMain.obj.

namespace nfs::frontend {
// One of four slots of a record in the table at 0x0091F41C: records are 0x34
// bytes, slots are 0x0C, and each record holds two triples 0x0C apart that this
// either clears or shifts one into the other.
//
// Which slot is chosen is where the care goes. The first argument picks between
// two mappings of the third; both are written as a compare against zero, but
// the second is spelled `neg cl; sbb ecx,ecx; add ecx,3`, which is 2 for a
// non-zero byte and 3 for a zero one — the reverse sense of the first, and the
// sort of thing that reads as its own opposite.
void NFS_THISCALL RollTriple(void* /*self*/, unsigned selector, unsigned index,
                            unsigned char flag) {
    const unsigned slot = (selector == 1) ? (flag == 0 ? 1u : 0u)
                                          : (flag != 0 ? 2u : 3u);
    unsigned* const record = reinterpret_cast<unsigned*>(
        NFS_AT(bss_0091F41C) + index * 0x34 + slot * 0x0c);
    if (slot == 0 || slot == 2) {
        record[1] = record[4];
        record[2] = record[5];
        record[0] = record[3];
        record[4] = 0;
        record[5] = 0;
        record[3] = 0;
    } else {
        record[1] = 0;
        record[2] = 0;
        record[0] = 0;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00628560, nfs::frontend::RollTriple);
NFS_DIAGNOSTIC_CODE(0x00628560, nfs::frontend::RollTriple);
