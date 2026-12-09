#include "game/frontend/widgets/fe_group.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// CollectMatch, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x005B1CE0. Walks the chain at +0x4C of the object looking for the link that
// answers for the key at +0x10 of the argument, and on the first one that does,
// writes the pair 0x005B1B60 hands back into the table at +0xAC, at sixteen
// bytes a row and four bytes into the row, stepping the count at +0xB4.
//
// A link whose kind at +0x18 is five is asked twice: 0x005AE890 first, and only
// if that says nothing does the key have to match +0x10 of the link outright.
// Every other kind has to match outright. Both roads end in the same call and
// in the same two words being written out; the original keeps a separate pair
// of stack slots for each road, and there is nothing in that but the way MSVC
// laid the frame out.
void NFS_THISCALL CollectMatch_5b1ce0(void* self, void* request) {
    if (request == nullptr) { return; }

    void* link = At<void*>(self, 0x4c);
    const unsigned key = At<unsigned>(request, 0x10);
    if (link == nullptr) { return; }

    do {
        unsigned taken[2] = {0, 0};
        bool held = false;

        if (At<int>(link, 0x18) == 5) {
            FEObject* const asked =
                static_cast<FEGroup*>(link)->FindDescendant(key);
            if (asked != nullptr || key == At<unsigned>(link, 0x10)) {
                held = ::nfs::CodeAt<char(unsigned, void*, unsigned*)>(0x005b1b60u)(key, link, taken) != 0;
            }
        } else if (key == At<unsigned>(link, 0x10)) {
            held = ::nfs::CodeAt<char(unsigned, void*, unsigned*)>(0x005b1b60u)(
                       key, link, taken) != 0;
        }

        if (held) {
            const unsigned count = At<unsigned>(self, 0xb4);
            unsigned char* const row =
                At<unsigned char*>(self, 0xac) + count * 16u + 4u;
            At<unsigned>(self, 0xb4) = count + 1u;
            At<unsigned>(row, 0x0) = taken[0];
            At<unsigned>(row, 0x4) = taken[1];
            return;
        }

        link = At<void*>(link, 0x4);
    } while (link != nullptr);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b1ce0, nfs::frontend::CollectMatch_5b1ce0);
NFS_DIAGNOSTIC_CODE(0x005b1ce0, nfs::frontend::CollectMatch_5b1ce0);
