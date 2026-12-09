#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::sweep01 {

// A four-by-four transform applied to a run of four-component vectors. The
// element is fixed by the code that carries it, not by us.
struct Element48 {
    unsigned head[7];
    float key;
    unsigned tail[4];
};
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

// The two moves the original writes as instructions rather than as calls.
// Spelled as loops they would be handed to memcpy at -O3, and the original makes
// no call there; spelled this way they are also the only faithful reading of
// an overlapping forward run, which is what the unpacker below needs.
inline void CopyWords(void* destination, const void* source, unsigned count) {
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(count)
                     :
                     : "memory", "cc");
}

}  // namespace

// ---------------------------------------------------------------------------
// Ranges and containers.

// 0x006740D0, `ret 0x8`: erase of a half-open range from a vector of
// twenty-four byte elements. The tail is moved down over the hole, the count
// is reduced, and the answer is the element the hole opened at -- or the new
// end, where the hole reached it.
//
// The null test around the move of each element is the original's own: MSVC
// wrote the destination through a pointer it had just formed and tested, and
// the test stays where it stood.
void* NFS_THISCALL EraseRange_6740d0(void* self, void* first, void* last) {
    if (first == last) {
        return first;
    }
    char* const base = At<char*>(self, 4);
    const int erased_at =
        static_cast<int>(static_cast<char*>(first) - base) / 24;
    const int erased =
        static_cast<int>(static_cast<char*>(last) - static_cast<char*>(first)) /
        24;

    if (At<int>(self, 0xc) - erased - erased_at != 0) {
        unsigned to = static_cast<unsigned>(erased_at) * 24u;
        unsigned from = static_cast<unsigned>(erased_at + erased) * 24u;
        unsigned moved = 0;
        do {
            char* const destination = At<char*>(self, 4) + to;
            if (destination != nullptr) {
                CopyWords(destination, At<char*>(self, 4) + from, 6);
            }
            ++moved;
            from += 24;
            to += 24;
        } while (moved < static_cast<unsigned>(At<int>(self, 0xc) - erased -
                                               erased_at));
    }

    const int left = At<int>(self, 0xc) - erased;
    At<int>(self, 0xc) = left;
    if (static_cast<unsigned>(erased_at) < static_cast<unsigned>(left)) {
        return At<char*>(self, 4) + erased_at * 24;
    }
    return At<char*>(self, 4) + left * 24;
}

// 0x00695EE0, `ret`: push_heap over elements of forty-eight bytes keyed on the
// float at +0x1C. The element arrives by value, forty-eight bytes of it, and
// the caller takes them off. The hole walks towards `top` while the parent
// compares greater; the comparison stops on "less or equal", so a NaN parent
// stops it too.
void PushHeap_695ee0(Element48* base, int hole, int top, Element48 value) {
    int parent = (hole - 1) / 2;
    while (top < hole) {
        if (!(base[parent].key > value.key)) {
            break;
        }
        CopyWords(&base[hole], &base[parent], 12);
        hole = parent;
        parent = (parent - 1) / 2;
    }
    CopyWords(&base[hole], &value, 12);
}

// 0x00643730, `ret 0x8`: the pair of bounds a red-black tree answers with. The
// header hangs at +0x4 of the object, the root at +0x4 of the header, the key
// at +0xC of a node and the nil mark at +0x15. The lower bound is written
// first and the upper second, and the answer is the pair itself.
void* NFS_THISCALL EqualRange_643730(void* self, void** result,
                                     const unsigned* key) {
    void* upper = At<void*>(self, 4);
    void* node = At<void*>(upper, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (wanted >= At<unsigned>(node, 0xc)) {
                node = At<void*>(node, 8);
            } else {
                upper = node;
                node = At<void*>(node, 0);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }

    void* lower = At<void*>(self, 4);
    node = At<void*>(lower, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                lower = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }

    result[0] = lower;
    result[1] = upper;
    return result;
}

}  // namespace nfs::sweep01

NFS_BIND_CODE(0x006740d0, nfs::sweep01::EraseRange_6740d0);
NFS_DIAGNOSTIC_CODE(0x006740d0, nfs::sweep01::EraseRange_6740d0);
NFS_BIND_CODE(0x00695ee0, nfs::sweep01::PushHeap_695ee0);
NFS_DIAGNOSTIC_CODE(0x00695ee0, nfs::sweep01::PushHeap_695ee0);
NFS_BIND_CODE(0x00643730, nfs::sweep01::EqualRange_643730);
NFS_DIAGNOSTIC_CODE(0x00643730, nfs::sweep01::EqualRange_643730);
