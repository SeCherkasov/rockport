#include "core/fill.h"
#include "game/race/objects/gameplay_object.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"
#include "core/original_data/shared/objects.h"

namespace nfs::b17 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

}  // namespace

}  // namespace nfs::b17


namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;
using nfs::b17::Bytes;
using nfs::b17::Global;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;
using nfs::b17::Bytes;
using nfs::b17::Global;

}  // namespace nfs::stl

namespace nfs::race {

// ======================================================= unknown ====

using nfs::b17::At;
using nfs::b17::Bytes;
using nfs::b17::Global;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;
using nfs::b17::Bytes;

// 0x005DB5E0. Three dwords, one at a time and in this order -- the original
// interleaves its loads and stores (load, store, load, store, load, store), so
// an overlapping destination sees the same result only if we do the same. No
// memcpy and no struct assignment here.
void* NFS_THISCALL CopyTriple_5db5e0(void* self, void* out) {
    const char* const source = Bytes(self, 0x58);
    At<unsigned>(out, 0x0) = At<unsigned>(source, 0x0);
    At<unsigned>(out, 0x4) = At<unsigned>(source, 0x4);
    At<unsigned>(out, 0x8) = At<unsigned>(source, 0x8);
    return out;
}

using nfs::b17::At;

// 0x005E1780. Step the cursor at +0 along the chain at +0x24 until a node
// whose mask word at +0x18 meets the filter at +4, and null the cursor when
// the sentinel held at 0x0091DFF8 comes round. The first step is taken before
// anything is tested.
//
// The twin of 0x005E1970, which is already ours, down to the sentinel: that
// one watches 0x0091DFE4 and this one 0x0091DFF8, so the bodies differ and
// each keeps its own.
void NFS_THISCALL Advance_5e1780(void* self) {
    void* node = At<void*>(At<void*>(self, 0), 0x24);
    At<void*>(self, 0) = node;
    while (node != GameplayObjectRegistry::MarkerHead()) {
        const unsigned mask = At<unsigned short>(At<void*>(self, 0), 0x18);
        if ((At<unsigned>(self, 4) & mask) != 0u) {
            return;
        }
        node = At<void*>(At<void*>(self, 0), 0x24);
        At<void*>(self, 0) = node;
    }
    At<void*>(self, 0) = nullptr;
}

using nfs::b17::At;
using nfs::b17::Bytes;
using nfs::b17::Global;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::race

NFS_BIND_CODE(0x005db5e0, nfs::race::CopyTriple_5db5e0);
NFS_DIAGNOSTIC_CODE(0x005db5e0, nfs::race::CopyTriple_5db5e0);
NFS_BIND_CODE(0x005e1780, nfs::race::Advance_5e1780);
NFS_DIAGNOSTIC_CODE(0x005e1780, nfs::race::Advance_5e1780);
