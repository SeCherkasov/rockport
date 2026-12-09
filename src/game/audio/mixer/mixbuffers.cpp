#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// The per-entry mix buffers whose table address stands in 0x009C22F4
// (audio/voicemix.cpp and audio/framespread.cpp index it the same way).

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00820D77, 14 bytes. Answers the buffer of entry `index`: the table is
// the word at 0x009C22F4 (one dereference), the entry a word of it. No
// caller or table entry in the image. Cdecl, one word, bare `ret`.
void* MixBuffer_820d77(int index) {
    return Global<void**>(NFS_AT(bss_009C22F4))[index];
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00820d77, nfs::audio::MixBuffer_820d77);
NFS_DIAGNOSTIC_CODE(0x00820d77, nfs::audio::MixBuffer_820d77);
