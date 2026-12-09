#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void ElementCentre_524ee0(void* element, float* across, float* down);
void ElementFarCorner_515140(void* element, float* across, float* down);
void ElementOrigin_514fd0(void* element, float* across, float* down);
}  // namespace nfs::frontend



// CollectBounds, zFe.obj.

namespace nfs::frontend {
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

}  // namespace

// 0x00542360. cdecl with four stack arguments -- a node, the box to widen, and
// the two offsets the node sits at -- and no cleanup of its own. It answers
// whether it understood the node.
//
// The kind at +0x18 chooses out of a table of twelve: kind five walks the
// children at +0x64, kind eight is refused outright, and the other ten measure
// the node itself. Anything outside one to twelve is refused.
//
// A kind-five node measures each child into a box of its own that starts at
// plus and minus forty thousand and folds the answer into the caller's box --
// smallest of the two lows, largest of the two highs, and both comparisons put
// the unordered answer on the side that changes nothing.
//
// Each child is placed by two calls to 0x00524EE0, which fills one float
// through each of its two pointers. The first offset comes from the *second*
// call's first answer and the second from the *first* call's second answer;
// that crossing is what the original does.
bool CollectBounds_542360(void* node, float* box, float first, float second) {
    if (node == nullptr) {
        return false;
    }

    const unsigned kind = Read<unsigned>(node, 0x18) - 1u;
    if (kind > 0xbu) {
        return false;
    }

    using Split = void(void*, float*, float*);

    if (kind == 4) {
        unsigned char* child = Read<unsigned char*>(node, 0x64);
        if (child == nullptr) {
            return true;
        }
        do {
            float mine[4];
            Write<unsigned>(mine, 0x0, 0x471c4000u);
            Write<unsigned>(mine, 0x4, 0x471c4000u);
            Write<unsigned>(mine, 0x8, 0xc71c4000u);
            Write<unsigned>(mine, 0xc, 0xc71c4000u);

            float lower = 0.0f;
            float lower_second = 0.0f;
            ::nfs::Named<Split>(&::nfs::frontend::ElementCentre_524ee0)(node, &lower, &lower_second);

            float upper = 0.0f;
            float upper_second = 0.0f;
            ::nfs::Named<Split>(&::nfs::frontend::ElementCentre_524ee0)(node, &upper, &upper_second);

            const float along = upper + first;
            const float across = lower_second + second;

            if (CollectBounds_542360(child, mine, along, across)) {
                if (mine[0] < box[0]) {
                    Write<unsigned>(box, 0x0, Read<unsigned>(mine, 0x0));
                }
                if (mine[2] > box[2]) {
                    Write<unsigned>(box, 0x8, Read<unsigned>(mine, 0x8));
                }
                if (mine[1] < box[1]) {
                    Write<unsigned>(box, 0x4, Read<unsigned>(mine, 0x4));
                }
                if (mine[3] > box[3]) {
                    Write<unsigned>(box, 0xc, Read<unsigned>(mine, 0xc));
                }
            }

            child = Read<unsigned char*>(child, 4);
        } while (child != nullptr);
        return true;
    }

    if (kind == 7) {
        return false;
    }

    ::nfs::Named<Split>(&::nfs::frontend::ElementOrigin_514fd0)(node, box, box + 1);
    ::nfs::Named<Split>(&::nfs::frontend::ElementFarCorner_515140)(node, box + 2, box + 3);
    box[0] = box[0] + first;
    box[2] = box[2] + first;
    box[1] = box[1] + second;
    box[3] = box[3] + second;
    return true;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00542360, nfs::frontend::CollectBounds_542360);
NFS_DIAGNOSTIC_CODE(0x00542360, nfs::frontend::CollectBounds_542360);
