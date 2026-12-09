#include "core/hook.h"
#include "core/original.h"

// Bodies of zEagl4Anim.obj that have no file of their own yet.

namespace nfs::leaf18 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// --------------------------------------------------- 0x00499620, 0x00499660

// Two readers off the same cursor. The cursor is a pointer to a pointer: each
// word is read through it, and the cursor is then stepped by one word. The
// first word is read before any step and the last step happens after the last
// read, so a run of N words moves the cursor by N.
//
// Both give the cursor back. Neither is reached by a `call` anywhere in the
// image -- their addresses are taken and handed on -- so nothing here can say
// whether the answer is looked at, and eax holds the cursor on the way out of
// the original either way.
unsigned** ReadFourWords_499620(unsigned** cursor, void* dest) {
    At<unsigned>(dest, 0x0) = **cursor;
    *cursor += 1;
    At<unsigned>(dest, 0x4) = **cursor;
    *cursor += 1;
    At<unsigned>(dest, 0x8) = **cursor;
    *cursor += 1;
    At<unsigned>(dest, 0xc) = **cursor;
    *cursor += 1;
    return cursor;
}

}  // namespace nfs::leaf18

namespace nfs::leaf18 {
unsigned** ReadThreeWords_499660(unsigned** cursor, void* dest) {
    At<unsigned>(dest, 0x10) = **cursor;
    *cursor += 1;
    At<unsigned>(dest, 0x14) = **cursor;
    *cursor += 1;
    At<unsigned>(dest, 0x18) = **cursor;
    *cursor += 1;
    return cursor;
}

}  // namespace nfs::leaf18

NFS_BIND_CODE(0x00499620, nfs::leaf18::ReadFourWords_499620);
NFS_DIAGNOSTIC_CODE(0x00499620, nfs::leaf18::ReadFourWords_499620);
NFS_BIND_CODE(0x00499660, nfs::leaf18::ReadThreeWords_499660);
NFS_DIAGNOSTIC_CODE(0x00499660, nfs::leaf18::ReadThreeWords_499660);
