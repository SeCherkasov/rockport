#include "game/render/geometry/quad_buffers.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The twenty-first slice of the band.
//
// The quad writer is the first thing here that touches a global cursor: it
// takes four twenty-four-byte records off the front of a buffer, fills them in
// and moves the cursor on. The check that there is room is made before the
// cursor is stepped, and it is an unsigned one, so a cursor already past the
// end is caught by it.
//
// The list search is MSVC's own unrolling of a plain walk: four records are
// tried per turn while at least four are left, then the rest one at a time. It
// is spelled out here the way it is spelled out there. The comparison is exact
// equality on three floats, so a record holding a value that is not a number
// never matches, not even itself.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. A `const float` name is
// not a narrowing at -O3 when the expression is already made of floats, and a
// cast is not one either; the volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// A list node holds its next at nought and its three floats at eight.
inline bool SameTriple(const void* node, const void* value) {
    return At<float>(node, 0x08) == At<float>(value, 0x00) &&
           At<float>(node, 0x0c) == At<float>(value, 0x04) &&
           At<float>(node, 0x10) == At<float>(value, 0x08);
}

inline const void* Advance(const void* node) {
    return At<const void*>(node, 0x00);
}

// The walk itself. Four at a time while four are left, then the rest singly;
// what comes back is either the matching node or the one past the last, which
// for this list is the head again.
const void* SearchTriple(const void* node, const void* value, int count) {
    unsigned seen = 0;

    if (count >= 4) {
        do {
            if (SameTriple(node, value)) { return node; }
            node = Advance(node);
            if (SameTriple(node, value)) { return node; }
            node = Advance(node);
            if (SameTriple(node, value)) { return node; }
            node = Advance(node);
            if (SameTriple(node, value)) { return node; }
            node = Advance(node);
            seen += 4;
        } while (seen < static_cast<unsigned>(count) - 3);
    }

    while (seen < static_cast<unsigned>(count)) {
        if (SameTriple(node, value)) { return node; }
        node = Advance(node);
        ++seen;
    }

    return node;
}

}  // namespace

// Two points laid out from a frame reached through the object at twenty and
// fifty-two: one five lengths along the frame's second row ahead of its place
// and one the same distance behind, both lifted three lengths along the first
// row. A frame whose word at five hundred and fifty-two says three is left
// alone. The frame is fetched twice through the same pair of pointers, which is
// what the original does.


// Four twenty-four-byte records appended to the buffer the cursor at
// 0x0093cb1c points into, spread around a box's place by its two half-extents:
// the second row taken away and added, the first row taken away and added. Each
// record carries three floats, a word that is the same in all four, and two
// more words that walk the box's corners. Nothing is written when the object's
// first byte is nought, when the cursor is null, or when it has reached the end
// held at 0x0093cb20.
void NFS_THISCALL AppendSpreadQuad(void* self, const void* box) {
    if (At<unsigned char>(self, 0x00) == 0) { return; }

    auto& buffer = ::nfs::render::QuadBuffers::Global();
    char* base = static_cast<char*>(buffer.vertexData);
    if (base == nullptr) { return; }
    if (reinterpret_cast<unsigned>(base) >=
        reinterpret_cast<unsigned>(buffer.vertexEnd)) {
        return;
    }

    const long double leadSum =
        At<float>(box, 0x40) + Wide(At<float>(box, 0x30));
    const long double acrossSum =
        At<float>(box, 0x44) + Wide(At<float>(box, 0x34));
    const float throughSum =
        Narrow(At<float>(box, 0x48) + Wide(At<float>(box, 0x38)));

    const float leadDifference =
        Narrow(At<float>(box, 0x30) - Wide(At<float>(box, 0x40)));
    const float acrossDifference =
        Narrow(At<float>(box, 0x34) - Wide(At<float>(box, 0x44)));
    const float throughDifference =
        Narrow(At<float>(box, 0x38) - Wide(At<float>(box, 0x48)));

    At<float>(base, 0x00) = At<float>(box, 0x00) - leadSum;
    At<float>(base, 0x04) = At<float>(box, 0x04) - acrossSum;
    At<float>(base, 0x08) = At<float>(box, 0x08) - Wide(throughSum);
    At<int>(base, 0x0c) = At<int>(box, 0x10);
    At<int>(base, 0x10) = At<int>(box, 0x14);
    At<int>(base, 0x14) = At<int>(box, 0x18);

    At<float>(base, 0x18) = leadDifference + Wide(At<float>(box, 0x00));
    At<float>(base, 0x1c) = acrossDifference + Wide(At<float>(box, 0x04));
    At<float>(base, 0x20) = throughDifference + Wide(At<float>(box, 0x08));
    At<int>(base, 0x24) = At<int>(box, 0x10);
    At<int>(base, 0x28) = At<int>(box, 0x1c);
    At<int>(base, 0x2c) = At<int>(box, 0x18);

    At<float>(base, 0x30) = leadSum + At<float>(box, 0x00);
    At<float>(base, 0x34) = acrossSum + At<float>(box, 0x04);
    At<float>(base, 0x38) = throughSum + Wide(At<float>(box, 0x08));
    At<int>(base, 0x3c) = At<int>(box, 0x10);
    At<int>(base, 0x40) = At<int>(box, 0x1c);
    At<int>(base, 0x44) = At<int>(box, 0x20);

    At<float>(base, 0x48) = At<float>(box, 0x00) - Wide(leadDifference);
    At<float>(base, 0x4c) = At<float>(box, 0x04) - Wide(acrossDifference);
    At<float>(base, 0x50) = At<float>(box, 0x08) - Wide(throughDifference);
    At<int>(base, 0x54) = At<int>(box, 0x10);
    At<int>(base, 0x58) = At<int>(box, 0x14);
    At<int>(base, 0x5c) = At<int>(box, 0x20);

    buffer.vertexData = base + 0x60;
}

// The first node of a list whose three floats match a value exactly, written
// into the place the caller gave for the answer and given back in the same
// register. The list holds its head at four and its length at eight, and the
// walk starts at the head's next.
void* FindTripleInList(void* result, const void* list, const void* value) {
    const void* node = At<const void*>(At<const void*>(list, 0x04), 0x00);
    const int count = At<int>(list, 0x08);

    At<const void*>(result, 0x00) = SearchTriple(node, value, count);
    return result;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006d1e30, nfs::math::AppendSpreadQuad);
NFS_DIAGNOSTIC_CODE(0x006d1e30, nfs::math::AppendSpreadQuad);
NFS_BIND_CODE(0x005d4170, nfs::math::FindTripleInList);
NFS_DIAGNOSTIC_CODE(0x005d4170, nfs::math::FindTripleInList);
