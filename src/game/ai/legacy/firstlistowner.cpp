#include "core/hook.h"
#include "core/original.h"

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

inline unsigned char* Bytes(void* p) { return static_cast<unsigned char*>(p); }

}  // namespace

namespace nfs::ai {

// 0x00410D40 -- the owner of the first node on the list whose head sits at
// +0x44, or nothing when the list is empty.
//
// The head is a node in its own right, so "empty" is the node pointing at the
// head itself; the second test, against zero, is the original's and is kept
// even though a well-formed list never trips it. The owner starts four bytes
// before the node.
void* NFS_THISCALL FirstListOwner_410d40(void* self) {
    void* const head = Bytes(self) + 0x44;
    unsigned char* const first = At<unsigned char*>(head, 0x00u);
    if (first == head || first == nullptr) {
        return nullptr;
    }
    return first - 4;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00410d40, nfs::ai::FirstListOwner_410d40);
NFS_DIAGNOSTIC_CODE(0x00410d40, nfs::ai::FirstListOwner_410d40);
