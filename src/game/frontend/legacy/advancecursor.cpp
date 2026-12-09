#include <string.h>
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/text/original_data/objects.h"

namespace nfs::frontend {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006C2470. Move the cursor at 0x00982C20 by the step, clamped to the limit
// at 0x00982C1C above and to nought below. Both clamps are the `setle`/`dec`/
// `and` idiom in the original; they say the same thing.
void AdvanceCursor_6c2470(int step) {
    if (NFS_OBJ(lineEditorActiveWord) == 0u) {
        return;
    }
    int value = Global<int>(NFS_AT(lineEditorCaret)) + step;
    const int limit = Global<int>(NFS_AT(lineEditorLength));
    if (value >= limit) {
        value = limit;
    }
    if (value <= 0) {
        value = 0;
    }
    Global<int>(NFS_AT(lineEditorCaret)) = value;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006c2470, nfs::frontend::AdvanceCursor_6c2470);
NFS_DIAGNOSTIC_CODE(0x006c2470, nfs::frontend::AdvanceCursor_6c2470);
