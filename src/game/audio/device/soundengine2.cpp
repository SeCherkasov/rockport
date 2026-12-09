#include "platform/audio.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/preserve.h"

// Unpreparing a run of wave headers; belongs next to audio/soundengine.cpp,
// whose CloseWave walks the same 0x8E0-byte header records.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// WINMM imports, stdcall: waveInUnprepareHeader (0x00890414) and
// waveOutUnprepareHeader (0x00890418), (handle, header, size).
using Unprepare865900Fn = unsigned __attribute__((stdcall))(void* handle,
                                                            void* header,
                                                            unsigned size);

// 0x00865900, 72 bytes. For `count` headers of 0x8E0 bytes from `headers`
// on, unprepares each (size 0x20) with the device handle: through
// waveInUnprepareHeader when the stack word is zero, waveOutUnprepareHeader
// otherwise (`jne` to `call ebp`). Both import slots are read once before
// the loop; a count of zero or less does nothing (`jle`). Count in eax,
// headers in ecx, handle in edi, all read before any write; the flag is the
// one stack word, re-read each turn; cdecl, bare `ret`, nothing answered.
// No call site or reference remains in the image.
void UnprepareBody_865900(int count, unsigned char* headers, void* handle,
                          int playback) {
    if (count <= 0) {
        return;
    }
    auto* const capture =
        ::nfs::platform::audio::CaptureUnprepareCaptureHeader();
    auto* const output =
        ::nfs::platform::audio::CaptureUnprepareOutputHeader();
    int left = count;
    do {
        // Opaque: the original tests the word every turn; GCC would
        // otherwise unswitch the loop into two copies of the call.
        if (::nfs::Opaque(playback) == 0) {
            capture(handle, headers, 0x20);
        } else {
            output(handle, headers, 0x20);
        }
        headers += 0x8e0;
        --left;
    } while (left != 0);
}

}  // namespace

NFS_TAKE_EAX_ECX_EDI_CDECL_R(1, void, Unprepare_865900,
                             ([[maybe_unused]] int count,
                              [[maybe_unused]] unsigned char* headers,
                              [[maybe_unused]] void* handle,
                              [[maybe_unused]] int playback),
                             UnprepareBody_865900)

}  // namespace nfs::audio

NFS_BIND_CODE(0x00865900, nfs::audio::Unprepare_865900);
NFS_DIAGNOSTIC_CODE(0x00865900, nfs::audio::Unprepare_865900);
