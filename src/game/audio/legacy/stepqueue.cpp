#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void PublishSpeechBanks_6ff060();
}  // namespace nfs::audio



// StepQueue, zSpeech.obj.

namespace nfs::sweep28 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& AtGlobal(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void Flush_6ff060() { ::nfs::Named<void()>(&::nfs::audio::PublishSpeechBanks_6ff060)(); }

}  // namespace

// ---------------------------------------------------------------------------
// 0x0070CDD0  247 bytes. One step of the ring buffer at +0x5c: the entry the
// read cursor points at is dispatched onto three bits of the global status
// word, the cursor advances and the count drops. The ring is a table of pages,
// four entries to a page, which is what the shift by two and the subtraction
// of the quotient come to.
//
// The tail is a jump: when all three bits are set the low bit is set as well
// and control leaves through 0x006FF060 without returning here.
void StepQueue_70cdd0(void* queue) {
    if (At<unsigned>(queue, 0x68) != 0) {
        const unsigned cursor = At<unsigned>(queue, 0x64);
        const unsigned page = cursor >> 2;
        const unsigned within = cursor - page * 4;
        unsigned row = page;
        if (At<unsigned>(queue, 0x60) <= page) {
            row = page - At<unsigned>(queue, 0x60);
        }
        unsigned* const* const pages = At<unsigned**>(queue, 0x5c);
        const unsigned kind = pages[row][within];

        void* status = nullptr;
        switch (kind) {
            case 0:
                status = AtGlobal<void*>(NFS_AT_INT(bss_00992230));
                At<unsigned>(status, 0x28) |= 0x80u;
                break;
            case 1: {
                int* const table = AtGlobal<int*>(NFS_AT_INT(bss_0099226C));
                AtGlobal<int*>(NFS_AT_INT(bss_00992270)) = table;
                const int count = table[0];
                for (int i = 0; i < count; ++i) {
                    At<int>(queue, 0x24) +=
                        AtGlobal<int*>(NFS_AT_INT(bss_00992270))[i + 1];
                }
                status = AtGlobal<void*>(NFS_AT_INT(bss_00992230));
                At<unsigned>(status, 0x28) |= 0x100u;
                break;
            }
            case 2:
                status = AtGlobal<void*>(NFS_AT_INT(bss_00992230));
                At<unsigned>(status, 0x28) |= 0x40u;
                break;
            default:
                break;
        }

        if (At<unsigned>(queue, 0x68) != 0) {
            const unsigned next = At<unsigned>(queue, 0x64) + 1;
            At<unsigned>(queue, 0x64) = next;
            if (At<unsigned>(queue, 0x60) * 4 <= next) {
                At<unsigned>(queue, 0x64) = 0;
            }
            const unsigned left = At<unsigned>(queue, 0x68) - 1;
            At<unsigned>(queue, 0x68) = left;
            if (left == 0) {
                At<unsigned>(queue, 0x64) = 0;
            }
        }
    }

    void* const status = AtGlobal<void*>(NFS_AT_INT(bss_00992230));
    const unsigned word = At<unsigned>(status, 0x28);
    if (((word >> 6) & 1) != 0 && ((word >> 8) & 1) != 0 &&
        ((word >> 7) & 1) != 0) {
        At<unsigned>(status, 0x28) |= 1u;
        Flush_6ff060();
    }
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x0070cdd0, nfs::sweep28::StepQueue_70cdd0);
NFS_DIAGNOSTIC_CODE(0x0070cdd0, nfs::sweep28::StepQueue_70cdd0);
