#include "platform/audio.h"
#include "core/hook.h"
#include "core/original.h"

// Native WINMM import entries route to platform audio. Voice capture, output
// and shared header preparation belong to the audio device owners.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The shapes shared by the imports below, all stdcall.
// handle, WAVEHDR (or MMTIME), its size: three words.
using WaveBlockFn = unsigned NFS_STDCALL(void* wave, void* block,
                                         unsigned size);
// handle: one word.
using WaveHandleFn = unsigned NFS_STDCALL(void* wave);
// handle out, device, WAVEFORMATEX, callback, instance, flags: six words.
using WaveOpenFn = unsigned NFS_STDCALL(void** wave, unsigned device,
                                        const void* format,
                                        unsigned callback,
                                        unsigned instance, unsigned flags);
// device, capabilities out, their size: three words.
using WaveCapsFn = unsigned NFS_STDCALL(unsigned device, void* caps,
                                        unsigned size);
// no words.
using WaveCountFn = unsigned NFS_STDCALL();

}  // namespace

// 0x008673C2, 6 bytes. waveOutPrepareHeader (slot 0x00890420): handle,
// WAVEHDR, its size. stdcall, three words.
unsigned NFS_STDCALL WaveOutPrepareHeader_8673c2(void* wave, void* header,
                                                 unsigned size) {
    return ::nfs::platform::audio::PrepareOutputHeader(wave, header, size);
}

// 0x008673C8, 6 bytes. waveInPrepareHeader (slot 0x0089041C): handle,
// WAVEHDR, its size. stdcall, three words.
unsigned NFS_STDCALL WaveInPrepareHeader_8673c8(void* wave, void* header,
                                                unsigned size) {
    return ::nfs::platform::audio::PrepareCaptureHeader(wave, header, size);
}

// 0x008673CE, 6 bytes. waveOutUnprepareHeader (slot 0x00890418): handle,
// WAVEHDR, its size. stdcall, three words.
unsigned NFS_STDCALL WaveOutUnprepareHeader_8673ce(void* wave,
                                                   void* header,
                                                   unsigned size) {
    return ::nfs::platform::audio::UnprepareOutputHeader(wave, header, size);
}

// 0x008673D4, 6 bytes. waveInUnprepareHeader (slot 0x00890414): handle,
// WAVEHDR, its size. stdcall, three words.
unsigned NFS_STDCALL WaveInUnprepareHeader_8673d4(void* wave, void* header,
                                                  unsigned size) {
    return ::nfs::platform::audio::UnprepareCaptureHeader(wave, header, size);
}

// 0x008673DA, 6 bytes. waveInClose (slot 0x00890410): handle. stdcall,
// one word.
unsigned NFS_STDCALL WaveInClose_8673da(void* wave) {
    return ::nfs::platform::audio::CloseWaveCapture(wave);
}

// 0x008673E0, 6 bytes. waveInOpen (slot 0x0089040C): handle out, device,
// format, callback, instance, flags. stdcall, six words.
unsigned NFS_STDCALL WaveInOpen_8673e0(void** wave, unsigned device,
                                       const void* format,
                                       unsigned callback, unsigned instance,
                                       unsigned flags) {
    return ::nfs::platform::audio::OpenWaveCapture(wave, device, format, callback,
                                            instance, flags);
}

// 0x008673E6, 6 bytes. waveInReset (slot 0x00890408): handle. stdcall,
// one word.
unsigned NFS_STDCALL WaveInReset_8673e6(void* wave) {
    return ::nfs::platform::audio::ResetCapture(wave);
}

// 0x008673EC, 6 bytes. waveInGetDevCapsA (slot 0x00890404): device,
// WAVEINCAPSA out, its size. stdcall, three words.
unsigned NFS_STDCALL WaveInGetDevCapsA_8673ec(unsigned device, void* caps,
                                              unsigned size) {
    return ::nfs::platform::audio::CaptureCapabilities(device, caps, size);
}

// 0x008673F2, 6 bytes. waveInGetNumDevs (slot 0x00890400). stdcall, no
// words.
unsigned NFS_STDCALL WaveInGetNumDevs_8673f2() {
    return ::nfs::platform::audio::CaptureDeviceCount();
}

// 0x008673F8, 6 bytes. waveOutClose (slot 0x008903F8): handle. stdcall,
// one word.
unsigned NFS_STDCALL WaveOutClose_8673f8(void* wave) {
    return ::nfs::platform::audio::CloseWaveOutput(wave);
}

// 0x008673FE, 6 bytes. waveOutOpen (slot 0x008903F4): handle out, device,
// format, callback, instance, flags. stdcall, six words.
unsigned NFS_STDCALL WaveOutOpen_8673fe(void** wave, unsigned device,
                                        const void* format,
                                        unsigned callback,
                                        unsigned instance, unsigned flags) {
    return ::nfs::platform::audio::OpenWaveOutput(wave, device, format, callback,
                                            instance, flags);
}

// 0x00867404, 6 bytes. waveOutReset (slot 0x008903F0): handle. stdcall,
// one word.
unsigned NFS_STDCALL WaveOutReset_867404(void* wave) {
    return ::nfs::platform::audio::ResetOutput(wave);
}

// 0x0086740A, 6 bytes. waveOutGetDevCapsA (slot 0x008903C4): device,
// WAVEOUTCAPSA out, its size. stdcall, three words.
unsigned NFS_STDCALL WaveOutGetDevCapsA_86740a(unsigned device, void* caps,
                                               unsigned size) {
    return ::nfs::platform::audio::OutputCapabilities(device, caps, size);
}

// 0x00867410, 6 bytes. waveOutGetNumDevs (slot 0x008903C8). stdcall, no
// words.
unsigned NFS_STDCALL WaveOutGetNumDevs_867410() {
    return ::nfs::platform::audio::OutputDeviceCount();
}

// 0x00867416, 6 bytes. waveOutWrite (slot 0x008903CC): handle, WAVEHDR,
// its size. stdcall, three words.
unsigned NFS_STDCALL WaveOutWrite_867416(void* wave, void* header,
                                         unsigned size) {
    return ::nfs::platform::audio::WriteOutput(wave, header, size);
}

// 0x0086741C, 6 bytes. waveOutGetPosition (slot 0x008903D0): handle,
// MMTIME out, its size. stdcall, three words.
unsigned NFS_STDCALL WaveOutGetPosition_86741c(void* wave, void* time,
                                               unsigned size) {
    return ::nfs::platform::audio::OutputPosition(wave, time, size);
}

// 0x00867422, 6 bytes. waveOutSetVolume (slot 0x008903D4): handle, volume.
// stdcall, two words.
using SetVolume867422Fn = unsigned NFS_STDCALL(void* wave, unsigned volume);

unsigned NFS_STDCALL WaveOutSetVolume_867422(void* wave, unsigned volume) {
    return ::nfs::platform::audio::OutputVolume(wave, volume);
}

// 0x00867428, 6 bytes. waveInStart (slot 0x008903D8): handle. stdcall,
// one word.
unsigned NFS_STDCALL WaveInStart_867428(void* wave) {
    return ::nfs::platform::audio::StartCapture(wave);
}

// 0x0086742E, 6 bytes. waveInAddBuffer (slot 0x008903DC): handle,
// WAVEHDR, its size. stdcall, three words.
unsigned NFS_STDCALL WaveInAddBuffer_86742e(void* wave, void* header,
                                            unsigned size) {
    return ::nfs::platform::audio::QueueCapture(wave, header, size);
}

// 0x00867434, 6 bytes. waveInGetPosition (slot 0x008903E0): handle,
// MMTIME out, its size. stdcall, three words.
unsigned NFS_STDCALL WaveInGetPosition_867434(void* wave, void* time,
                                              unsigned size) {
    return ::nfs::platform::audio::CapturePosition(wave, time, size);
}

// 0x0086743A, 6 bytes. waveInStop (slot 0x008903FC): handle. stdcall, one
// word.
unsigned NFS_STDCALL WaveInStop_86743a(void* wave) {
    return ::nfs::platform::audio::StopCapture(wave);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008673c2, nfs::net::WaveOutPrepareHeader_8673c2);
NFS_DIAGNOSTIC_CODE(0x008673c2, nfs::net::WaveOutPrepareHeader_8673c2);
NFS_BIND_CODE(0x008673c8, nfs::net::WaveInPrepareHeader_8673c8);
NFS_DIAGNOSTIC_CODE(0x008673c8, nfs::net::WaveInPrepareHeader_8673c8);
NFS_BIND_CODE(0x008673ce, nfs::net::WaveOutUnprepareHeader_8673ce);
NFS_DIAGNOSTIC_CODE(0x008673ce, nfs::net::WaveOutUnprepareHeader_8673ce);
NFS_BIND_CODE(0x008673d4, nfs::net::WaveInUnprepareHeader_8673d4);
NFS_DIAGNOSTIC_CODE(0x008673d4, nfs::net::WaveInUnprepareHeader_8673d4);
NFS_BIND_CODE(0x008673da, nfs::net::WaveInClose_8673da);
NFS_DIAGNOSTIC_CODE(0x008673da, nfs::net::WaveInClose_8673da);
NFS_BIND_CODE(0x008673e0, nfs::net::WaveInOpen_8673e0);
NFS_DIAGNOSTIC_CODE(0x008673e0, nfs::net::WaveInOpen_8673e0);
NFS_BIND_CODE(0x008673e6, nfs::net::WaveInReset_8673e6);
NFS_DIAGNOSTIC_CODE(0x008673e6, nfs::net::WaveInReset_8673e6);
NFS_BIND_CODE(0x008673ec, nfs::net::WaveInGetDevCapsA_8673ec);
NFS_DIAGNOSTIC_CODE(0x008673ec, nfs::net::WaveInGetDevCapsA_8673ec);
NFS_BIND_CODE(0x008673f2, nfs::net::WaveInGetNumDevs_8673f2);
NFS_DIAGNOSTIC_CODE(0x008673f2, nfs::net::WaveInGetNumDevs_8673f2);
NFS_BIND_CODE(0x008673f8, nfs::net::WaveOutClose_8673f8);
NFS_DIAGNOSTIC_CODE(0x008673f8, nfs::net::WaveOutClose_8673f8);
NFS_BIND_CODE(0x008673fe, nfs::net::WaveOutOpen_8673fe);
NFS_DIAGNOSTIC_CODE(0x008673fe, nfs::net::WaveOutOpen_8673fe);
NFS_BIND_CODE(0x00867404, nfs::net::WaveOutReset_867404);
NFS_DIAGNOSTIC_CODE(0x00867404, nfs::net::WaveOutReset_867404);
NFS_BIND_CODE(0x0086740a, nfs::net::WaveOutGetDevCapsA_86740a);
NFS_DIAGNOSTIC_CODE(0x0086740a, nfs::net::WaveOutGetDevCapsA_86740a);
NFS_BIND_CODE(0x00867410, nfs::net::WaveOutGetNumDevs_867410);
NFS_DIAGNOSTIC_CODE(0x00867410, nfs::net::WaveOutGetNumDevs_867410);
NFS_BIND_CODE(0x00867416, nfs::net::WaveOutWrite_867416);
NFS_DIAGNOSTIC_CODE(0x00867416, nfs::net::WaveOutWrite_867416);
NFS_BIND_CODE(0x0086741c, nfs::net::WaveOutGetPosition_86741c);
NFS_DIAGNOSTIC_CODE(0x0086741c, nfs::net::WaveOutGetPosition_86741c);
NFS_BIND_CODE(0x00867422, nfs::net::WaveOutSetVolume_867422);
NFS_DIAGNOSTIC_CODE(0x00867422, nfs::net::WaveOutSetVolume_867422);
NFS_BIND_CODE(0x00867428, nfs::net::WaveInStart_867428);
NFS_DIAGNOSTIC_CODE(0x00867428, nfs::net::WaveInStart_867428);
NFS_BIND_CODE(0x0086742e, nfs::net::WaveInAddBuffer_86742e);
NFS_DIAGNOSTIC_CODE(0x0086742e, nfs::net::WaveInAddBuffer_86742e);
NFS_BIND_CODE(0x00867434, nfs::net::WaveInGetPosition_867434);
NFS_DIAGNOSTIC_CODE(0x00867434, nfs::net::WaveInGetPosition_867434);
NFS_BIND_CODE(0x0086743a, nfs::net::WaveInStop_86743a);
NFS_DIAGNOSTIC_CODE(0x0086743a, nfs::net::WaveInStop_86743a);
