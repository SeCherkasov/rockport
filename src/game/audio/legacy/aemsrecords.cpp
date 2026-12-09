#include "core/hook.h"
#include "core/original.h"

// Records of the AEMS player code (unassigned_19.obj, next to
// SNDAEMSI_updateenvelope in audio/modulation.cpp): the first live entry
// of a table picks the current value; a base plus offsets, capped.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00819B90, 46 bytes. The record's flag table sits at the record plus the
// half-word +0x0 and has the byte +0x2 entries; the first non-zero entry i
// copies the word +0x8+4i to +0x4. Without one +0x4 stays. Answers +0x4.
// Cdecl, bare `ret`.
unsigned PickFirstLive_819b90(void* record) {
    unsigned char* const flags =
        static_cast<unsigned char*>(record) + At<unsigned short>(record, 0x0);
    for (int i = 0; i < At<unsigned char>(record, 0x2); ++i) {
        if (At<unsigned>(flags, i * 4) != 0) {
            At<unsigned>(record, 0x4) = At<unsigned>(record, 0x8 + i * 4);
            break;
        }
    }
    return At<unsigned>(record, 0x4);
}

// 0x0081A7A6, 39 bytes. The word +0x8 plus the byte +0x0 minus one words
// from +0xC on, capped at the word +0x4 (signed). Cdecl, bare `ret`.
int SumCapped_81a7a6(void* record) {
    int total = At<int>(record, 0x8);
    const int count = At<unsigned char>(record, 0x0);
    for (int i = 1; i < count; ++i) {
        total += At<int>(record, 0xc + (i - 1) * 4);
    }
    const int cap = At<int>(record, 0x4);
    if (total > cap) {
        total = cap;
    }
    return total;
}

// 0x00819BBE, 36 bytes. Whether any of the byte +0x0 words from +0x4 on
// is non-zero: answers 1 at the first such word, 0 without one. Cdecl,
// bare `ret`.
int AnyLive_819bbe(void* record) {
    const int count = At<unsigned char>(record, 0x0);
    for (int i = 0; i < count; ++i) {
        if (At<unsigned>(record, 0x4 + i * 4) != 0) {
            return 1;
        }
    }
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00819b90, nfs::audio::PickFirstLive_819b90);
NFS_DIAGNOSTIC_CODE(0x00819b90, nfs::audio::PickFirstLive_819b90);
NFS_BIND_CODE(0x0081a7a6, nfs::audio::SumCapped_81a7a6);
NFS_DIAGNOSTIC_CODE(0x0081a7a6, nfs::audio::SumCapped_81a7a6);
NFS_BIND_CODE(0x00819bbe, nfs::audio::AnyLive_819bbe);
NFS_DIAGNOSTIC_CODE(0x00819bbe, nfs::audio::AnyLive_819bbe);
