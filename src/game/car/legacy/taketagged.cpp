#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep01 {
}  // namespace nfs::sweep01



// TakeTagged, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline void CopyWords(void* to, const void* from, unsigned words) {
    void* destination = to;
    const void* source = from;
    unsigned count = words;
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(count)
                     :
                     : "memory");
}

inline void ZeroWords(void* to, unsigned words) {
    void* destination = to;
    unsigned count = words;
    unsigned zero = 0u;
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(zero)
                     : "memory");
}
using RepostFn = void NFS_THISCALL(void*, void*);

}  // namespace

// 0x0067B890. The newest record with this tag, moved to the head.
//
// The ring holds 0x108-byte records from +0x10, with how many are live at
// +0x00, the head at +0x04, the next place to write at +0x08 and the ring's
// length at +0x0C. The search walks the head index downwards, wrapping through
// the length when it goes below zero, and gives up after as many steps as there
// are live records.
//
// The record found is copied out, the ring is shortened, and the copy goes back
// through 0x006798F0 -- which is what puts it at the head. The answer is the
// head record either way. The original tests that answer against null before
// returning it; the address is the object's own plus at least sixteen, so the
// test can never fail, and it is left standing rather than tidied away.
void* NFS_THISCALL TakeTagged_67b890(void* self, unsigned tag) {
    alignas(4) unsigned char copy[0x108];

    const int live = At<int>(self, 0x00);
    unsigned char* found = nullptr;

    if (live > 0) {
        int cursor = At<int>(self, 0x04);
        int steps = 0;
        for (;;) {
            int index = cursor;
            if (cursor < 0) {
                index = At<int>(self, 0x0c) + cursor;
            }
            unsigned char* const candidate =
                static_cast<unsigned char*>(self) + 0x10 + index * 0x108;
            if (At<unsigned>(candidate, 0x04) == tag) {
                found = candidate;
                break;
            }
            ++steps;
            --cursor;
            if (steps >= At<int>(self, 0x00)) {
                break;
            }
        }
    }

    if (found != nullptr) {
        At<unsigned>(copy, 0x00) = At<unsigned>(found, 0x00);
        At<unsigned>(copy, 0x04) = At<unsigned>(found, 0x04);
        int next = At<int>(self, 0x08);
        CopyWords(copy + 8, found + 8, 0x40);

        const int last = At<int>(self, 0x0c) - 1;
        ++next;
        At<int>(self, 0x08) = next;
        if (next > last) {
            At<int>(self, 0x08) = 0;
        }
        At<int>(self, 0x00) = live - 1;

        ::nfs::CodeAt<RepostFn>(0x006798f0u)(self, copy);

        void* const head =
            static_cast<unsigned char*>(self) + 0x10 + At<int>(self, 0x04) * 0x108;
        if (head != nullptr) {
            return head;
        }
    }

    At<unsigned>(copy, 0x04) = tag;
    At<unsigned>(copy, 0x00) = 0u;
    ZeroWords(copy + 8, 0x40);
    ::nfs::CodeAt<RepostFn>(0x006798f0u)(self, copy);

    return static_cast<unsigned char*>(self) + 0x10 + At<int>(self, 0x04) * 0x108;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067b890, nfs::car::TakeTagged_67b890);
NFS_DIAGNOSTIC_CODE(0x0067b890, nfs::car::TakeTagged_67b890);
