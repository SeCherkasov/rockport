#include "core/hook.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"

// Remaining unrelated handle-table and record helpers.
// WorldEventQueue owns the former event-pool lifecycle.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00894200 as the instruction stream carries it.
constexpr float kThousand = 1000.0f;

}  // namespace

// -------------------------------------------------------------- leaves -----

// 0x007250F0. Fill a record from eleven arguments; a null record is left
// alone. The second argument is a pointer to three consecutive words that
// land at +0x58, +0x5C and +0x60. The stores are written in the order the
// original makes them, because the reads through `triple` sit between them
// and the two could overlap.
void WriteFields_7250f0(void* record, void* triple, unsigned second,
                        unsigned third, unsigned fourth, unsigned fifth,
                        unsigned sixth, unsigned seventh, unsigned eighth,
                        unsigned ninth, unsigned tenth) {
    if (record == nullptr) {
        return;
    }
    At<unsigned>(record, 0x4c) = third;
    At<unsigned>(record, 0x68) = second;
    At<unsigned>(record, 0x64) = fourth;
    At<unsigned>(record, 0x6c) = fifth;
    At<unsigned>(record, 0x58) = At<unsigned>(triple, 0x0);
    At<unsigned>(record, 0x5c) = At<unsigned>(triple, 0x4);
    At<unsigned>(record, 0x60) = At<unsigned>(triple, 0x8);
    At<unsigned>(record, 0x70) = sixth;
    At<unsigned>(record, 0x74) = seventh;
    At<unsigned>(record, 0x78) = eighth;
    At<unsigned>(record, 0x50) = ninth;
    At<unsigned>(record, 0x94) = tenth;
}

// 0x00725200. The octagonal distance between two integer points: the larger
// of the two axis differences plus a quarter of the smaller. Both shifts are
// arithmetic in the original, and both operands are already non-negative by
// the time they are shifted.
int Distance_725200(int firstX, int firstY, int secondX, int secondY) {
    int dx = firstX - secondX;
    if (dx < 0) {
        dx = -dx;
    }
    int dy = firstY - secondY;
    if (dy < 0) {
        dy = -dy;
    }
    if (dx > dy) {
        return (dy >> 2) + dx;
    }
    return (dx >> 2) + dy;
}

// 0x007251A0. Take the object at +0x40, build the point a thousand units
// along the pair at +0x50/+0x54 from the pair at +0x40/+0x44, and hand it to
// 0x00467160 with that same object as `this`. The third component of the
// point is zero. The two words 0x00467160 writes back are never looked at --
// the original leaves that buffer on its own stack and returns.
void Sub_7251a0(void* owner) {
    void* const object = At<void*>(owner, 0x40);
    float point[3];
    point[0] = At<float>(object, 0x50) * kThousand + At<float>(object, 0x40);
    point[1] = At<float>(object, 0x54) * kThousand + At<float>(object, 0x44);
    point[2] = 0.0f;
    float discarded[2];
    ::nfs::CodeAt<void NFS_THISCALL(void*, float*, float*)>(0x00467160u)(
        object, point, discarded);
}

// 0x00725760 and 0x00725770. The reference count of whatever is passed in
// lives at +0x08 and is stepped without a test either way.
void Increment_725760(void* object) {
    ++At<unsigned>(object, 0x8);
}

void Decrement_725770(void* object) {
    --At<unsigned>(object, 0x8);
}

// 0x00725C20. Splice `self` into a doubly linked list ahead of `node`:
// self takes node's successor, node takes self. The four stores are in the
// original's order, which matters when self and node are the same link.
void NFS_THISCALL LinkAfter_725c20(void* self, void* node) {
    void* const following = At<void*>(node, 0x0);
    At<void*>(node, 0x0) = self;
    At<void*>(following, 0x4) = self;
    At<void*>(self, 0x4) = node;
    At<void*>(self, 0x0) = following;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007250f0, nfs::world::WriteFields_7250f0);
NFS_DIAGNOSTIC_CODE(0x007250f0, nfs::world::WriteFields_7250f0);
NFS_BIND_CODE(0x007251a0, nfs::world::Sub_7251a0);
NFS_DIAGNOSTIC_CODE(0x007251a0, nfs::world::Sub_7251a0);
NFS_BIND_CODE(0x00725200, nfs::world::Distance_725200);
NFS_DIAGNOSTIC_CODE(0x00725200, nfs::world::Distance_725200);
NFS_BIND_CODE(0x00725760, nfs::world::Increment_725760);
NFS_DIAGNOSTIC_CODE(0x00725760, nfs::world::Increment_725760);
NFS_BIND_CODE(0x00725770, nfs::world::Decrement_725770);
NFS_DIAGNOSTIC_CODE(0x00725770, nfs::world::Decrement_725770);
NFS_BIND_CODE(0x00725c20, nfs::world::LinkAfter_725c20);
NFS_DIAGNOSTIC_CODE(0x00725c20, nfs::world::LinkAfter_725c20);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x0045cad0, nfs::world::LinkAfter_725c20);
NFS_DIAGNOSTIC_CODE(0x0045cad0, nfs::world::LinkAfter_725c20);
