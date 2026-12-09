#include "core/hook.h"
#include "core/original.h"
namespace nfs::sweep25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The one virtual slot shape this file needs over and over: a call through
// the object's own table, this in ecx.
inline void** VTable(void* object) {
    return *reinterpret_cast<void***>(object);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0044A810 and 0x0044A860: call one virtual on every object of an intrusive
// list and keep the first non-zero answer. The link sits four bytes into the
// object, so the object is the link minus four and the list head is the
// subject's own link field -- which makes the end of the walk the subject
// itself.
template <unsigned Slot>
unsigned char NFS_THISCALL AskEveryone(void* self) {
    using AskFn = unsigned char NFS_THISCALL(void*);

    unsigned char* const head = Bytes(self, 0x4);
    unsigned char* link = At<unsigned char*>(self, 0x4);
    unsigned char* node = link != nullptr ? link - 4 : nullptr;
    unsigned char answer = 0;
    while (node != head - 4) {
        const unsigned char said =
            reinterpret_cast<AskFn*>(VTable(node)[Slot / 4u])(node);
        if (answer == 0) {
            answer = said;
        }
        link = At<unsigned char*>(node, 0x4);
        node = link != nullptr ? link - 4 : nullptr;
    }
    return answer;
}

}  // namespace nfs::sweep25

NFS_BIND_CODE(0x0044a810, nfs::sweep25::AskEveryone<0x14u>);
NFS_DIAGNOSTIC_CODE(0x0044a810, nfs::sweep25::AskEveryone<0x14u>);
NFS_BIND_CODE(0x0044a860, nfs::sweep25::AskEveryone<0x18u>);
NFS_DIAGNOSTIC_CODE(0x0044a860, nfs::sweep25::AskEveryone<0x18u>);
