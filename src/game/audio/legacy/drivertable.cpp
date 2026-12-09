#include "core/hook.h"
#include "core/original.h"

// The sound library's flat function table at 0x0090BCA0 (unassigned_19.obj),
// whose entries take the record they work on as their one word.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0081A7CD, 19 bytes. Entry at 0x0090BCBC: the record's +0x4 minus its
// +0x8, raised to its +0x0 when below it (signed, `jge` keeps the
// difference). Cdecl, `ret`.
int Room_81a7cd(void* record) {
    const int difference = At<int>(record, 0x4) - At<int>(record, 0x8);
    const int floor = At<int>(record, 0x0);
    return difference >= floor ? difference : floor;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081a7cd, nfs::audio::Room_81a7cd);
NFS_DIAGNOSTIC_CODE(0x0081a7cd, nfs::audio::Room_81a7cd);
