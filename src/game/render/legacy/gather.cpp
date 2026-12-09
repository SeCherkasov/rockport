#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"
#include "core/original_data/shared/objects.h"
#include "game/render/resources/scene_resource_chunks.h"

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

}  // namespace

}  // namespace nfs::b17


namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;
using nfs::b17::Global;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;
using nfs::b17::Global;

}  // namespace nfs::stl

namespace nfs::render {

// ======================================================= unknown ====

using nfs::b17::At;
using nfs::b17::Global;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

// 0x004FDFD0. eax is left holding the argument, so the answer is declared as
// the pointer rather than void.
void* NotifyLibOfDeletion(void* self) {
    At<int>(self, 0x0c) = 0;
    return self;
}

// 0x00502820. Walk the list whose head link sits at 0x0091C170 for the entry
// whose key at +0x0C matches, and answer the default object at 0x008F23E8
// when the walk comes back round to the head.
//
// A node is its link minus four, and a null link becomes a null node rather
// than minus four -- both are the original's, and the second is what makes a
// broken list read address 0x0C on the next turn instead of stopping. The
// walk is written over addresses rather than pointers so that stays a read
// and not something the compiler is entitled to delete.
//
// Compare the link itself so the sentinel never needs a fake material prefix.
void* Find_502820(unsigned key) {
    const unsigned anchor = reinterpret_cast<unsigned>(SceneResourceChunks::MaterialAnchor());
    unsigned link = Global<unsigned>(anchor);
    for (;;) {
        if (link == anchor) {
            return NFS_OBJ(data_008F23E8);
        }
        const unsigned node = link != 0u ? link - 4u : 0u;
        if (*reinterpret_cast<unsigned*>(node + 0x0cu) == key) {
            return reinterpret_cast<void*>(node);
        }
        link = *reinterpret_cast<unsigned*>(node + 4u);
    }
}

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Global;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::render

NFS_BIND_CODE(0x004fdfd0, nfs::render::NotifyLibOfDeletion);
NFS_DIAGNOSTIC_CODE(0x004fdfd0, nfs::render::NotifyLibOfDeletion);
NFS_BIND_CODE(0x00502820, nfs::render::Find_502820);
NFS_DIAGNOSTIC_CODE(0x00502820, nfs::render::Find_502820);
