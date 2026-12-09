#include "core/hook.h"
#include "core/original.h"

// Entries of the flat stage-function table at 0x0090BC40 (cdecl, one word:
// the stage record). Its other entries are in audio/voicequeries.cpp,
// audio/recordrewrite.cpp and audio/audio825a40.cpp.

namespace nfs::net {
// Ours in net/field18.cpp: `mov eax,[esp+4]; mov eax,[eax+0x18];
// ret`, the same bytes as entry 2 below.
int Field18_83e390(const void* self);
}  // namespace nfs::net

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x008196C2, 12 bytes (table entry 0). Takes the word at +0x10: answers
// it and leaves zero behind (`and [ecx+0x10],0`). cdecl, one word, bare
// `ret`.
unsigned Take10_8196c2(void* record) {
    const unsigned value = At<unsigned>(record, 0x10);
    At<unsigned>(record, 0x10) = 0;
    return value;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008196c2, nfs::audio::Take10_8196c2);
NFS_DIAGNOSTIC_CODE(0x008196c2, nfs::audio::Take10_8196c2);
// 0x008196D6, 8 bytes (table entry 2): the word at +0x18 of the argument;
// the same bytes as 0x0083E390.
NFS_BIND_CODE(0x008196d6, nfs::net::Field18_83e390);
NFS_DIAGNOSTIC_CODE(0x008196d6, nfs::net::Field18_83e390);
