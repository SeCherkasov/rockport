#include "core/hook.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/world/collision/collision_world_publication.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void* NFS_THISCALL WGridNode_iterator_GetIndPtr(void* self);
}  // namespace nfs::world



// CollectWithinReach, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline void Write(void* base, int offset, T value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where), sizeof value);
    return value;
}

}  // namespace

// 0x00784170. Four stack arguments and `ret 0x10`: it takes them off the stack
// itself, so it is stdcall, not cdecl.
//
// For every identifier in the span the first argument describes -- a base at
// +4 and a count at +0xC, both re-read on every turn because the callee below
// may move them -- it looks the identifier up in the table the object at
// 0x009B38A8 keeps at +0x20, builds a cursor over what it found, and steps
// that cursor with 0x0077A740 until it runs out.
//
// Every element the cursor yields carries a packed identifier in its first
// word. Its high half names a kind: a kind of 0xA8C or more resolves to
// nothing, a whole word of 0x8000 or more goes through the map at
// grid +0x18 (the grid pointer is at 0x009B3890); other words
// indexes the array at 0x009B38A0 by the high half and then steps 0x70 bytes
// per unit of the low half.
//
// What resolves is kept when it lies inside a circle: the reach is the fourth
// argument plus the element's own at +0xC, and the distance is measured in two
// components only -- the first and the third. The original loads the second
// into its frame and never reads it back, and that is left as it stands.
// The comparison is `fcompp` against the squared reach with `test ah,0x41`
// after it, so equality and the unordered answer both fall on the side that
// throws the element away: a plain `>` says the same.
void NFS_THISCALL CollectWithinReach_784170(void* /*self*/, void* span, void* sink,
                                           const float* origin, float reach) {
    unsigned char* const owner = ReadAt<unsigned char*>(
        reinterpret_cast<unsigned>(&PublishedWGrid().activeGrid));

    unsigned* first = Read<unsigned*>(span, 4);
    if (first == Read<unsigned*>(span, 4) + Read<int>(span, 0xc)) {
        return;
    }

    do {
        unsigned char* const table = Read<unsigned char*>(owner, 0x20);
        unsigned char* found;
        __builtin_memcpy(&found, table + *first * 4u, sizeof found);

        if (found != nullptr) {
            unsigned char cursor[0x20];
            const int count = Read<unsigned char>(found, 0xa);
            Write<int>(cursor, 0x00, 2);
            Write<unsigned char*>(cursor, 0x04, found);
            Write<unsigned>(cursor, 0x0c, 0u);
            Write<unsigned char>(cursor, 0x10, 0);
            Write<unsigned char>(cursor, 0x11, 0);
            Write<unsigned>(cursor, 0x14, 0u);
            Write<int>(cursor, 0x08, count);

            if (count > 0) {
                Write<unsigned char*>(
                    cursor, 0x0c,
                    found + Read<unsigned short>(found, 0x10) + 0x14);
                Write<unsigned char>(cursor, 0x10, 1);
            }

            unsigned char* const outer = Read<unsigned char*>(found, 0);
            if (outer != nullptr) {
                unsigned char* const head = Read<unsigned char*>(outer, 4);
                Write<unsigned>(cursor, 0x14, Read<unsigned>(head, 0));
                Write<unsigned char>(cursor, 0x10, 1);
            }

            using Step = void* NFS_THISCALL(void*);
            for (void* element = ::nfs::Named<Step>(&::nfs::world::WGridNode_iterator_GetIndPtr)(cursor);
                 element != nullptr;
                 element = ::nfs::Named<Step>(&::nfs::world::WGridNode_iterator_GetIndPtr)(cursor)) {
                unsigned slot = Read<unsigned>(element, 0);
                const unsigned kind = slot >> 16;

                unsigned char* node = nullptr;
                if (static_cast<unsigned short>(kind) < 0xa8c) {
                    if (slot >= 0x8000u) {
                        unsigned char* const map =
                            ReadAt<unsigned char*>(reinterpret_cast<unsigned>(&::nfs::world::CollisionWorld().root));
                        using Index = unsigned* NFS_THISCALL(void*,
                                                             const unsigned*);
                        unsigned* const where =
                            ::nfs::CodeAt<Index>(0x00783490u)(
                                Read<void*>(map, 0x18), &slot);
                        __builtin_memcpy(&node, where, sizeof node);
                    } else {
                        unsigned char* array =
                            ReadAt<unsigned char*>(reinterpret_cast<unsigned>(&::nfs::world::CollisionWorld().instancePackTable));
                        unsigned char* group;
                        __builtin_memcpy(
                            &group,
                            array + static_cast<unsigned short>(kind) * 4u,
                            sizeof group);
                        if (group != nullptr) {
                            node = Read<unsigned char*>(group, 0x10) +
                                   static_cast<unsigned short>(slot) * 0x70u;
                        }
                    }
                }

                slot = reinterpret_cast<unsigned>(node);
                if (node == nullptr) {
                    continue;
                }

                const float along = Read<float>(node, 0x00) - origin[0];
                const float across = Read<float>(node, 0x08) - origin[2];
                const float span_of = reach + Read<float>(node, 0x0c);

                if (span_of * span_of > along * along + across * across &&
                    Read<unsigned char>(node, 0x20) == 0) {
                    using Keep = void NFS_THISCALL(void*, const unsigned*);
                    ::nfs::CodeAt<Keep>(0x00782150u)(sink, &slot);
                }
            }
        }

        ++first;
    } while (first != Read<unsigned*>(span, 4) + Read<int>(span, 0xc));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00784170, nfs::world::CollectWithinReach_784170);
NFS_DIAGNOSTIC_CODE(0x00784170, nfs::world::CollectWithinReach_784170);
