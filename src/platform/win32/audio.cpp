#include "platform/audio.h"
#include "platform/imports.h"
#include "core/original.h"

namespace nfs::platform::audio {
namespace {

template <class Method>
Method* DeviceMethod(void* object, unsigned offset) {
    auto* table = *static_cast<unsigned char**>(object);
    return *reinterpret_cast<Method**>(table + offset);
}

}  // namespace


int OpenOutputDevice(const void* id, void** device, void* outer) {
    using Import = int NFS_STDCALL(const void*, void**, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(DirectSoundCreate)))(id, device, outer);
}

int OpenCaptureDevice(const void* id, void** device, void* outer) {
    using Import = int NFS_STDCALL(const void*, void**, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(DirectSoundCaptureCreate)))(id, device, outer);
}

unsigned OutputCapabilities(unsigned device, void* caps, unsigned size) {
    using Import = unsigned NFS_STDCALL(unsigned, void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveOutGetDevCapsA)))(device, caps, size);
}

unsigned OutputDeviceCount() {
    using Import = unsigned NFS_STDCALL();
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveOutGetNumDevs)))();
}

unsigned WriteOutput(void* device, void* header, unsigned size) {
    using Import = unsigned NFS_STDCALL(void*, void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveOutWrite)))(device, header, size);
}

unsigned OutputPosition(void* device, void* time, unsigned size) {
    using Import = unsigned NFS_STDCALL(void*, void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveOutGetPosition)))(device, time, size);
}

unsigned OutputVolume(void* device, unsigned volume) {
    using Import = unsigned NFS_STDCALL(void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveOutSetVolume)))(device, volume);
}

unsigned StartCapture(void* device) {
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveInStart)))(device);
}

unsigned QueueCapture(void* device, void* header, unsigned size) {
    using Import = unsigned NFS_STDCALL(void*, void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveInAddBuffer)))(device, header, size);
}

unsigned CapturePosition(void* device, void* time, unsigned size) {
    using Import = unsigned NFS_STDCALL(void*, void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveInGetPosition)))(device, time, size);
}

unsigned ResetOutput(void* device) {
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveOutReset)))(device);
}

unsigned OpenWaveOutput(void* out, unsigned id, const void* format, unsigned callback, unsigned context, unsigned flags) {
    using Import = unsigned NFS_STDCALL(void*, unsigned, const void*, unsigned, unsigned, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveOutOpen)))(out, id, format, callback, context, flags);
}

unsigned CloseWaveOutput(void* device) {
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveOutClose)))(device);
}

unsigned StopCapture(void* device) {
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveInStop)))(device);
}

OutputCapabilitiesCallback* CaptureOutputCapabilities() {
    return *reinterpret_cast<OutputCapabilitiesCallback**>(NFS_IMPORT_AT(waveOutGetDevCapsA));
}

QueueCaptureCallback* CaptureQueueCapture() {
    return *reinterpret_cast<QueueCaptureCallback**>(NFS_IMPORT_AT(waveInAddBuffer));
}

int SetCooperativeMode(void* device, void* window, unsigned mode) {
    using Method = int NFS_STDCALL(void*, void*, unsigned);
    return DeviceMethod<Method>(device, 0x18u)(device, window, mode);
}

int CreateBuffer(void* device, void* description, void** buffer, void* outer) {
    using Method = int NFS_STDCALL(void*, void*, void**, void*);
    return DeviceMethod<Method>(device, 0x0cu)(device, description, buffer, outer);
}

int DeviceCaps(void* device, void* caps) {
    using Method = int NFS_STDCALL(void*, void*);
    return DeviceMethod<Method>(device, 0x10u)(device, caps);
}

unsigned ReleaseDevice(void* device) {
    using Method = unsigned NFS_STDCALL(void*);
    return DeviceMethod<Method>(device, 0x08u)(device);
}

unsigned ReleaseBuffer(void* buffer) {
    using Method = unsigned NFS_STDCALL(void*);
    return DeviceMethod<Method>(buffer, 0x08u)(buffer);
}

int BufferStatus(void* buffer, unsigned* status) {
    using Method = int NFS_STDCALL(void*, unsigned*);
    return DeviceMethod<Method>(buffer, 0x24u)(buffer, status);
}

int RestoreBuffer(void* buffer) {
    using Method = int NFS_STDCALL(void*);
    return DeviceMethod<Method>(buffer, 0x50u)(buffer);
}

int PlayBuffer(void* buffer, unsigned reserved, unsigned priority, unsigned flags) {
    using Method = int NFS_STDCALL(void*, unsigned, unsigned, unsigned);
    return DeviceMethod<Method>(buffer, 0x30u)(buffer, reserved, priority, flags);
}

int BufferPosition(void* buffer, unsigned* play, unsigned* write) {
    using Method = int NFS_STDCALL(void*, unsigned*, unsigned*);
    return DeviceMethod<Method>(buffer, 0x10u)(buffer, play, write);
}

int LockBuffer(void* buffer, unsigned offset, unsigned bytes, void** first,
               unsigned* firstBytes, void** second, unsigned* secondBytes,
               unsigned flags) {
    using Method = int NFS_STDCALL(void*, unsigned, unsigned, void**, unsigned*, void**, unsigned*, unsigned);
    return DeviceMethod<Method>(buffer, 0x2cu)(buffer, offset, bytes, first, firstBytes, second, secondBytes, flags);
}

int UnlockBuffer(void* buffer, void* first, unsigned firstBytes, void* second,
                 unsigned secondBytes) {
    using Method = int NFS_STDCALL(void*, void*, unsigned, void*, unsigned);
    return DeviceMethod<Method>(buffer, 0x4cu)(buffer, first, firstBytes, second, secondBytes);
}

int CreateCaptureBuffer(void* device, void* description, void** buffer, void* outer) {
    using Method = int NFS_STDCALL(void*, void*, void**, void*);
    return DeviceMethod<Method>(device, 0x0cu)(device, description, buffer, outer);
}

int StartCaptureBuffer(void* buffer, unsigned flags) {
    using Method = int NFS_STDCALL(void*, unsigned);
    return DeviceMethod<Method>(buffer, 0x24u)(buffer, flags);
}

long CaptureBufferPosition(void* buffer, unsigned* capture, unsigned* read) {
    using Method = long NFS_STDCALL(void*, unsigned*, unsigned*);
    return DeviceMethod<Method>(buffer, 0x10u)(buffer, capture, read);
}

long LockCaptureBuffer(void* buffer, unsigned offset, unsigned bytes, void** first,
                       unsigned* firstBytes, void** second, unsigned* secondBytes,
                       unsigned flags) {
    using Method = long NFS_STDCALL(void*, unsigned, unsigned, void**, unsigned*, void**, unsigned*, unsigned);
    return DeviceMethod<Method>(buffer, 0x20u)(buffer, offset, bytes, first, firstBytes, second, secondBytes, flags);
}

long UnlockCaptureBuffer(void* buffer, void* first, unsigned firstBytes,
                         void* second, unsigned secondBytes) {
    using Method = long NFS_STDCALL(void*, void*, unsigned, void*, unsigned);
    return DeviceMethod<Method>(buffer, 0x2cu)(buffer, first, firstBytes, second, secondBytes);
}

unsigned PrepareOutputHeader(void* wave, void* header, unsigned size) {
    using Import = unsigned NFS_STDCALL(void*, void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveOutPrepareHeader)))(wave, header, size);
}

unsigned PrepareCaptureHeader(void* wave, void* header, unsigned size) {
    using Import = unsigned NFS_STDCALL(void*, void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveInPrepareHeader)))(wave, header, size);
}

unsigned UnprepareOutputHeader(void* wave, void* header, unsigned size) {
    using Import = unsigned NFS_STDCALL(void*, void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveOutUnprepareHeader)))(wave, header, size);
}

unsigned UnprepareCaptureHeader(void* wave, void* header, unsigned size) {
    using Import = unsigned NFS_STDCALL(void*, void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveInUnprepareHeader)))(wave, header, size);
}

unsigned CloseWaveCapture(void* wave) {
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveInClose)))(wave);
}

unsigned OpenWaveCapture(void** wave, unsigned device, const void* format, unsigned callback, unsigned context, unsigned flags) {
    using Import = unsigned NFS_STDCALL(void**, unsigned, const void*, unsigned, unsigned, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveInOpen)))(wave, device, format, callback, context, flags);
}

unsigned ResetCapture(void* wave) {
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveInReset)))(wave);
}

unsigned CaptureCapabilities(unsigned device, void* caps, unsigned size) {
    using Import = unsigned NFS_STDCALL(unsigned, void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveInGetDevCapsA)))(device, caps, size);
}

unsigned CaptureDeviceCount() {
    using Import = unsigned NFS_STDCALL();
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(waveInGetNumDevs)))();
}

WaveResetCallback* CaptureResetCapture() {
    return *reinterpret_cast<WaveResetCallback**>(NFS_IMPORT_AT(waveInReset));
}

WaveResetCallback* CaptureResetOutput() {
    return *reinterpret_cast<WaveResetCallback**>(NFS_IMPORT_AT(waveOutReset));
}

WaveHeaderCallback* CaptureUnprepareCaptureHeader() {
    return *reinterpret_cast<WaveHeaderCallback**>(NFS_IMPORT_AT(waveInUnprepareHeader));
}

WaveHeaderCallback* CaptureUnprepareOutputHeader() {
    return *reinterpret_cast<WaveHeaderCallback**>(NFS_IMPORT_AT(waveOutUnprepareHeader));
}

}  // namespace nfs::platform::audio
