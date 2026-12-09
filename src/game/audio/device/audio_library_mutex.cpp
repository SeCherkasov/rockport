#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "platform/threads.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include <bit>

namespace nfs::audio {
int WaitRegistryMutex();
namespace {
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* volatile& Handle() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(bss_009C230C));
}

} // namespace

// Keep the nesting update inside the installed lock, and forward its result.
int AudioLibraryMutex::Enter() {
    const int result = AudioVoiceLaneState().enterHook();
    Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.lockDepth)) += 1;
    return result;
}

int AudioLibraryMutex::Leave() {
    Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.lockDepth)) -= 1;
    return AudioVoiceLaneState().leaveHook();
}

unsigned AudioLibraryMutex::Create() {
    void* const handle = platform::CreateMutex(nullptr, 0, nullptr);
    Handle() = handle;
    return reinterpret_cast<unsigned>(handle);
}
int AudioLibraryMutex::Close() {
    // Native close leaves the stored handle unchanged, including on failure.
    return platform::CloseHandle(Handle());
}
unsigned AudioLibraryMutex::Wait() {
    return platform::WaitForObject(Handle(), 0xffffffffu);
}
int AudioLibraryMutex::Release() {
    return platform::ReleaseMutex(Handle());
}
int AudioLibraryMutex::DefaultEnter() {
    return std::bit_cast<int>(Wait());
}
int AudioLibraryMutex::DefaultLeave() {
    return Release();
}
int AudioLibraryMutex::RegistryEnter() {
    return WaitRegistryMutex();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0081bccb, nfs::audio::AudioLibraryMutex::Enter);
NFS_DIAGNOSTIC_CODE(0x0081bccb, nfs::audio::AudioLibraryMutex::Enter);
NFS_BIND_CODE(0x0081bcd9, nfs::audio::AudioLibraryMutex::Leave);
NFS_DIAGNOSTIC_CODE(0x0081bcd9, nfs::audio::AudioLibraryMutex::Leave);
NFS_BIND_CODE(0x00821a5d, nfs::audio::AudioLibraryMutex::Create);
NFS_DIAGNOSTIC_CODE(0x00821a5d, nfs::audio::AudioLibraryMutex::Create);
NFS_BIND_CODE(0x00821a6e, nfs::audio::AudioLibraryMutex::Close);
NFS_DIAGNOSTIC_CODE(0x00821a6e, nfs::audio::AudioLibraryMutex::Close);
NFS_BIND_CODE(0x00821a7b, nfs::audio::AudioLibraryMutex::Wait);
NFS_DIAGNOSTIC_CODE(0x00821a7b, nfs::audio::AudioLibraryMutex::Wait);
NFS_BIND_CODE(0x00821a8a, nfs::audio::AudioLibraryMutex::Release);
NFS_DIAGNOSTIC_CODE(0x00821a8a, nfs::audio::AudioLibraryMutex::Release);
NFS_BIND_CODE(0x0081bcc1, nfs::audio::AudioLibraryMutex::DefaultEnter);
NFS_DIAGNOSTIC_CODE(0x0081bcc1, nfs::audio::AudioLibraryMutex::DefaultEnter);
NFS_BIND_CODE(0x0081bcc6, nfs::audio::AudioLibraryMutex::DefaultLeave);
NFS_DIAGNOSTIC_CODE(0x0081bcc6, nfs::audio::AudioLibraryMutex::DefaultLeave);
NFS_BIND_CODE(0x0081d77b, nfs::audio::AudioLibraryMutex::RegistryEnter);
NFS_DIAGNOSTIC_CODE(0x0081d77b, nfs::audio::AudioLibraryMutex::RegistryEnter);
