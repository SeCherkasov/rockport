#include "core/hook.h"
#include "core/original.h"

// The sound library's cell list (head, tail, count), appended to by
// StartStream_81c3d6.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00821BC8, 37 bytes. Appends `cell` to `list`: the cell's next +0x0 is
// cleared and its previous +0x4 takes the list's tail +0x4; the old tail's
// next (or, without one, the head +0x0) takes the cell; the count +0x8 goes
// up and the tail becomes the cell. Cdecl, bare `ret`.
void Append_821bc8(void* list, void* cell) {
    At<void*>(cell, 0x0) = nullptr;
    At<void*>(cell, 0x4) = At<void*>(list, 0x4);
    void* const tail = At<void*>(list, 0x4);
    if (tail != nullptr) {
        At<void*>(tail, 0x0) = cell;
    } else {
        At<void*>(list, 0x0) = cell;
    }
    At<int>(list, 0x8) += 1;
    At<void*>(list, 0x4) = cell;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00821bc8, nfs::audio::Append_821bc8);
NFS_DIAGNOSTIC_CODE(0x00821bc8, nfs::audio::Append_821bc8);
