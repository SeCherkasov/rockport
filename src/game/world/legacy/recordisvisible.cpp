#include "game/world/roads/road_network.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
unsigned char NFS_THISCALL WRoadNav_GetShortcutNumber(void* self);
}  // namespace nfs::world



// RecordIsVisible, zWorld2.obj.

// The visibility test of one traffic record, in seven flavours.

namespace nfs::world {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// The three tests every flavour ends with, in the order the original does them:
// bit 12 and bit 13 of the record's flags word veto outright, and bit 6 vetoes
// only when the caller's byte is clear.
inline bool TailAllows(unsigned flags) {
    if (((flags >> 12) & 1) != 0) {
        return false;
    }
    if (((flags >> 13) & 1) != 0) {
        return false;
    }
    return true;
}

}  // namespace

// 0x00773B60. thiscall, three stack arguments, `ret 0xC`, and the answer is a
// byte in al -- every exit is either `xor al,al` or `mov al,1`.
//
// The arguments are the record, a byte that says whether records marked in the
// flags word may still be shown, and the flavour, 0 to 6. A flavour above 6
// answers yes without looking at anything.
//
// The flags word lives at +0xA of the record, sixteen bits wide. Four of them
// matter: bit 6 ("marked" -- vetoes only when the caller's byte is clear),
// bit 7 ("has an owner" -- the flavour decides what that means), bit 12 and
// bit 13, both of which veto on their own.
//
// The shortcut owner is resolved by RoadNetwork::SegmentShortcutNumber
// (one stack argument, byte reply; native ECX is unused), then checked in three
// different ways:
//
//   flavour 2 -- handed to 0x0076FF00 together with the two words at +0x20 and
//                +0x24 of the object, on the sub-object at +0x2C;
//   flavour 4 -- compared against what 0x0076FDE0 answers for the same
//                sub-object. The original calls 0x0076FDE0 *first* and parks
//                its byte in the argument slot of the record, which is free by
//                then; the order is kept because both calls can have effects;
//   flavour 6 -- used as an index into the byte table at +0x28 of the object,
//                and a zero entry vetoes.
//
// Flavours 0 and 3 have no owner test at all; 0 also skips the bit 12 and 13
// pair, which is why it is written out rather than sharing the tail. Flavours
// 1 and 5 answer yes.
//
// Note that flavour 6 asks about bit 6 *last*, after bits 12 and 13, while
// every other flavour asks first. The answer differs only in which of two
// vetoes wins, and nothing here depends on that -- but it is the original's
// order and it is kept.
bool NFS_THISCALL RecordIsVisible_773b60(void* self, const void* record,
                                         unsigned char allow_marked,
                                         unsigned flavour) {
    unsigned char* const object = static_cast<unsigned char*>(self);

    if (flavour > 6 || flavour == 1 || flavour == 5) {
        return true;
    }

    const unsigned flags = Read<unsigned short>(record, 0xa);

    switch (flavour) {

        case 0:
            // The only flavour that never looks at bits 12 and 13.
            if (((flags >> 6) & 1) != 0 && allow_marked == 0) {
                return false;
            }
            return true;

        case 3:
            if (((flags >> 6) & 1) != 0 && allow_marked == 0) {
                return false;
            }
            return TailAllows(flags);

        case 2: {
            if (((flags >> 7) & 1) != 0) {
                const unsigned char owner =
                    RoadNetwork::SegmentShortcutNumber(record);
                const unsigned char allowed =
                    ::nfs::CodeAt<unsigned char NFS_THISCALL(void*, unsigned,
                                                             void*, void*)>(0x0076ff00u)(Read<void*>(object, 0x2c), owner,
                                     object + 0x20, object + 0x24);
                if (allowed == 0) {
                    return false;
                }
            }
            if (((flags >> 6) & 1) != 0 && allow_marked == 0) {
                return false;
            }
            return TailAllows(flags);
        }

        case 4: {
            if (((flags >> 7) & 1) != 0) {
                const unsigned char wanted =
                    ::nfs::Named<unsigned char NFS_THISCALL(void*)>(&::nfs::world::WRoadNav_GetShortcutNumber)(Read<void*>(object, 0x2c));
                const unsigned char owner =
                    RoadNetwork::SegmentShortcutNumber(record);
                if (owner != wanted) {
                    return false;
                }
            }
            if (((flags >> 6) & 1) != 0 && allow_marked == 0) {
                return false;
            }
            return TailAllows(flags);
        }

        default: {  // flavour == 6
            if (((flags >> 7) & 1) != 0) {
                const unsigned char owner =
                    RoadNetwork::SegmentShortcutNumber(record);
                const unsigned char* const table =
                    Read<const unsigned char*>(object, 0x28);
                if (table[owner] == 0) {
                    return false;
                }
            }
            if (((flags >> 12) & 1) != 0) {
                return false;
            }
            if (((flags >> 13) & 1) != 0) {
                return false;
            }
            if (((flags >> 6) & 1) == 0) {
                return true;
            }
            return allow_marked != 0;
        }
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00773b60, nfs::world::RecordIsVisible_773b60);
NFS_DIAGNOSTIC_CODE(0x00773b60, nfs::world::RecordIsVisible_773b60);
