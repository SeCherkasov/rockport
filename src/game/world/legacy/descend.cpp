#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::world {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
inline long double Wide(float value) { return value; }
using DescendFn = void* NFS_THISCALL(void*, void*, float, float, float);

}  // namespace

// 0x00651040. The leaf box that holds a point, or nothing.
//
// A child is entered when the point is inside its box on all three axes.
// Inside means strictly inside -- but a distance that is not a number counts
// as inside too, because the original branches on C0 alone and C0 is set both
// for "less" and for "unordered". That is why the test here reads as
// "leave when the distance is not less", not as "enter when it is".
void* NFS_THISCALL Descend_651040(void* self, void* node, float x, float y,
                                  float z) {
    const int count = *reinterpret_cast<const short*>(
        static_cast<unsigned char*>(node) + 0x0e);
    if (count <= 0) {
        return nullptr;
    }

    const short* const slots = reinterpret_cast<const short*>(
        static_cast<unsigned char*>(node) + 0x1c);

    for (int index = 0; index < count; ++index) {
        unsigned char* const box =
            At<unsigned char*>(self, 0x00) + static_cast<int>(slots[index]) * 48;

        if (__builtin_fabsl(Wide(x) - At<float>(box, 0x00)) >=
            At<float>(box, 0x10)) {
            continue;
        }
        if (__builtin_fabsl(Wide(y) - At<float>(box, 0x04)) >=
            At<float>(box, 0x14)) {
            continue;
        }
        if (__builtin_fabsl(Wide(z) - At<float>(box, 0x08)) >=
            At<float>(box, 0x18)) {
            continue;
        }

        if (*reinterpret_cast<const short*>(box + 0x0e) <= 0) {
            return box;
        }

        void* const found =
            ::nfs::Named<DescendFn>(&::nfs::world::Descend_651040)(self, box, x, y, z);
        if (found != nullptr) {
            return found;
        }
    }

    return nullptr;
}
// 0x006510F0, `ret 0xc` -- thiscall, three stack floats.
//
// The way into the walk above. The root box is the first of the same flat
// array, reached through the word at this+0x00, and the point has to be
// inside it on all three axes before anything below it is looked at.
//
// The three tests read exactly as the ones in 0x00651040 do -- C0 alone, so
// "leave when the distance is not less", and a distance that is not a number
// counts as inside. The last of them is written the other way round in the
// original, jumping onto the answer rather than away from it, which changes
// where the blocks lie and nothing else.
//
// A root with no children of its own is the answer; otherwise the walk goes on
// at its own address, carrying our own object as its first argument, because
// that is what the original leaves in ecx.
void* NFS_THISCALL Find_6510f0(void* self, float x, float y, float z) {
    unsigned char* const root = At<unsigned char*>(self, 0x00);
    if (root == nullptr) {
        return nullptr;
    }

    if (__builtin_fabsl(Wide(x) - At<float>(root, 0x00)) >=
        At<float>(root, 0x10)) {
        return nullptr;
    }
    if (__builtin_fabsl(Wide(y) - At<float>(root, 0x04)) >=
        At<float>(root, 0x14)) {
        return nullptr;
    }
    if (__builtin_fabsl(Wide(z) - At<float>(root, 0x08)) >=
        At<float>(root, 0x18)) {
        return nullptr;
    }

    if (*reinterpret_cast<const short*>(root + 0x0e) <= 0) {
        return root;
    }
    return ::nfs::Named<DescendFn>(&::nfs::world::Descend_651040)(self, root, x, y, z);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00651040, nfs::world::Descend_651040);
NFS_DIAGNOSTIC_CODE(0x00651040, nfs::world::Descend_651040);
NFS_BIND_CODE(0x006510f0, nfs::world::Find_6510f0);
NFS_DIAGNOSTIC_CODE(0x006510f0, nfs::world::Find_6510f0);
