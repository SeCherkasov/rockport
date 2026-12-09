#include "game/video/vp6/vp6_debug_overlay.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep53 {

namespace {

template <typename T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// The video decoder's frame geometry: how the three planes are sized, where
// they are allocated from, and the macroblock grid laid over them.
// ---------------------------------------------------------------------------

// 0x007ffeb9. Walks the macroblock grid and pushes each cell's signed byte
// into the emitter at 0x00806d1a. The row cursor starts at five and steps by
// 0x10, and so does the column one, because the emitter takes a byte offset
// inside a 0x10-wide cell rather than a cell index.
void Emit_7ffeb9(void* self) {
    const unsigned down = At<unsigned>(self, 0x22cu);
    const unsigned across = At<unsigned>(self, 0x230u);
    if (down == 0u) {
        return;
    }
    unsigned row = 5;
    for (unsigned outer = 0; outer < down; ++outer) {
        unsigned column = 0;
        for (unsigned inner = 0; inner < across; ++inner) {
            const signed char value = *reinterpret_cast<const signed char*>(
                At<unsigned>(self, 0x6f4u) +
                At<unsigned>(self, 0x230u) * outer + inner);
            video::Vp6DebugOverlay::Write(
                self, At<unsigned>(self, 0x1b8u) * row + column + 5,
                reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), value);
            column += 0x10;
        }
        row += 0x10;
    }
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007ffeb9, nfs::sweep53::Emit_7ffeb9);
NFS_DIAGNOSTIC_CODE(0x007ffeb9, nfs::sweep53::Emit_7ffeb9);
