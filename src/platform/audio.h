#pragma once

#include "platform/legacy_abi.h"

namespace nfs::platform::audio {

// Compatibility services for the existing 32-bit game. Handles and native
// request records are opaque; the backend preserves their binary contracts.
// DirectSound device and buffer operations. Descriptions/capabilities are native
// 32-bit records; their size fields, flags and HRESULTs pass through unchanged.
int SetCooperativeMode(void* device, void* window, unsigned mode);
int CreateBuffer(void* device, void* description, void** buffer, void* outer);
int DeviceCaps(void* device, void* caps);
unsigned ReleaseDevice(void* device);
unsigned ReleaseBuffer(void* buffer);
int BufferStatus(void* buffer, unsigned* status);
int RestoreBuffer(void* buffer);
int PlayBuffer(void* buffer, unsigned reserved, unsigned priority, unsigned flags);
int BufferPosition(void* buffer, unsigned* play, unsigned* write);
int LockBuffer(void* buffer, unsigned offset, unsigned bytes, void** first,
               unsigned* firstBytes, void** second, unsigned* secondBytes,
               unsigned flags);
int UnlockBuffer(void* buffer, void* first, unsigned firstBytes, void* second,
                 unsigned secondBytes);

// DirectSound capture uses distinct buffer slots from playback.
int CreateCaptureBuffer(void* device, void* description, void** buffer, void* outer);
int StartCaptureBuffer(void* buffer, unsigned flags);
long CaptureBufferPosition(void* buffer, unsigned* capture, unsigned* read);
long LockCaptureBuffer(void* buffer, unsigned offset, unsigned bytes, void** first,
                       unsigned* firstBytes, void** second, unsigned* secondBytes,
                       unsigned flags);
long UnlockCaptureBuffer(void* buffer, void* first, unsigned firstBytes,
                         void* second, unsigned secondBytes);

int OpenOutputDevice(const void* id, void** device, void* outer);
int OpenCaptureDevice(const void* id, void** device, void* outer);
unsigned OutputCapabilities(unsigned device, void* caps, unsigned size);
unsigned OutputDeviceCount();
unsigned WriteOutput(void* device, void* header, unsigned size);
unsigned OutputPosition(void* device, void* time, unsigned size);
unsigned OutputVolume(void* device, unsigned volume);
unsigned StartCapture(void* device);
unsigned QueueCapture(void* device, void* header, unsigned size);
unsigned CapturePosition(void* device, void* time, unsigned size);
unsigned ResetOutput(void* device);
unsigned OpenWaveOutput(void* out, unsigned id, const void* format, unsigned callback, unsigned context, unsigned flags);
unsigned CloseWaveOutput(void* device);
unsigned StopCapture(void* device);

using OutputCapabilitiesCallback = unsigned NFS_PLATFORM_CALL(unsigned, void*, unsigned);
OutputCapabilitiesCallback* CaptureOutputCapabilities();

using QueueCaptureCallback = unsigned NFS_PLATFORM_CALL(void*, void*, unsigned);
QueueCaptureCallback* CaptureQueueCapture();

unsigned PrepareOutputHeader(void* wave, void* header, unsigned size);
unsigned PrepareCaptureHeader(void* wave, void* header, unsigned size);
unsigned UnprepareOutputHeader(void* wave, void* header, unsigned size);
unsigned UnprepareCaptureHeader(void* wave, void* header, unsigned size);
unsigned CloseWaveCapture(void* wave);
unsigned OpenWaveCapture(void** wave, unsigned device, const void* format, unsigned callback, unsigned context, unsigned flags);
unsigned ResetCapture(void* wave);
unsigned CaptureCapabilities(unsigned device, void* caps, unsigned size);
unsigned CaptureDeviceCount();

using WaveResetCallback = unsigned NFS_PLATFORM_CALL(void*);
using WaveHeaderCallback = unsigned NFS_PLATFORM_CALL(void*, void*, unsigned);
WaveResetCallback* CaptureResetCapture();
WaveResetCallback* CaptureResetOutput();
WaveHeaderCallback* CaptureUnprepareCaptureHeader();
WaveHeaderCallback* CaptureUnprepareOutputHeader();

}  // namespace nfs::platform::audio
