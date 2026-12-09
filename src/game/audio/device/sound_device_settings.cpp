#include "game/audio/state/audio_clock_state.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/sound_device_settings.h"
#include "game/audio/device/sound_settings_page.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template <class T> volatile T& Cell(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

void StorePendingDeviceByte(unsigned value) {
    Cell<unsigned char>(NFS_AT(bss_009C231E)) = static_cast<unsigned char>(value);
}

// A borrowed view of the middleware's existing globals, not a new settings
// allocation. Byte and word widths are part of the device interface.
struct SettingsView {
    static volatile unsigned char& Mode() { return Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.firstChannels)); }
    static volatile unsigned char& Companion() { return Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.secondChannels)); }
    static volatile unsigned char& Channels() { return Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.voiceChannels)); }
    static volatile unsigned char& MarkerCount() { return Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.markerCount)); }
    static volatile unsigned short& Marker(unsigned index) {
        return Cell<unsigned short>(NFS_ADDR(AudioSettingsState().page.format.markers[0]) + index * 2u);
    }
    static void Restore();
    static void ClampFormat();
    static void CompactMarkers();
    static void PublishRate();
};

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned PublishDeviceByte(unsigned value) {
    unsigned opened;
    // Native 81ED4F..5D keeps the publication argument pending until after
    // the fresh device-up read. EBP anchors both compiler memory operands.
    __asm__ volatile(
        "pushl %[value]\n\t"
        "call %P[publish]\n\t"
        "movzbl %[deviceUp], %%eax\n\t"
        "addl $4, %%esp"
        : "=&a"(opened)
        : [value] "m"(value),
          [deviceUp] "m"(Cell<unsigned char>(NFS_ADDR(AudioCallbackState().library.ready))),
          [publish] "i"(::nfs::Named<void(unsigned)>(&StorePendingDeviceByte))
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return opened;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool LayoutAvailable(int mode) {
    unsigned char active; // Native scratch is deliberately not initialized.
    unsigned answer;
    // The lookup owns two cdecl words while the active byte is read. The
    // asm output models that physical scratch even if the provider leaves it.
    __asm__ volatile(
        "leal %[active], %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %[mode]\n\t"
        "call %P[query]\n\t"
        "cmpb $0, %[active]\n\t"
        "setne %%al\n\t"
        "movzbl %%al, %%eax\n\t"
        "addl $8, %%esp"
        : [active] "=m"(active), "=&a"(answer)
        : [mode] "m"(mode), [query] "i"(::nfs::Named<int(int, unsigned char*)>(
              &SoundSettingsPage::ReadLayoutActive))
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer != 0;
}

void SettingsView::Restore() {
    const unsigned char held = Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.deviceByte));
    void* to = &AudioSettingsState().page.format;
    const void* from = &AudioSettingsState().backup;
    unsigned count = 0x27;
    __asm__ volatile("rep movsl" : "+D"(to), "+S"(from), "+c"(count) : : "memory");
    Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.deviceByte)) = held;
}

void SettingsView::ClampFormat() {
    unsigned char mode = Mode();
    const unsigned char lowMode = Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.limits.minimumMode));
    if (mode < lowMode) { mode = lowMode; Mode() = mode; }
    const unsigned char highMode = Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.limits.maximumMode));
    if (mode > highMode) { mode = highMode; Mode() = mode; }
    const unsigned short lowSize = Cell<unsigned short>(NFS_ADDR(AudioSettingsState().page));
    auto& size = Cell<unsigned short>(NFS_ADDR(AudioSettingsState().page.format.rate));
    if (size < lowSize) size = lowSize;
    const unsigned short highSize = Cell<unsigned short>(NFS_ADDR(AudioSettingsState().page.limits.maximumRate));
    if (size > highSize) size = highSize;
    const unsigned char channelLimit = Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.limits.maximumVoiceChannels));
    if (Channels() > channelLimit) Channels() = channelLimit;
    auto& capacity = Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.streamSlotLimit));
    if (capacity > 0x20u) capacity = 0x20;
    auto& optional = Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.optionalFormat));
    if (optional != 0 && Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.limits.allowsOptionalFormat)) == 0) optional = 0;
    if (mode == 4 || mode == 2) {
        if (Companion() != 0) Companion() = 0;
    } else if (mode == 6 && Companion() == 0) {
        Mode() = 5;
        Companion() = 1;
    }
    const unsigned short channels = Channels();
    Cell<unsigned short>(NFS_ADDR(AudioCallbackState().library.voiceCount)) = channels;
    if (static_cast<short>(channels) > 0x100)
        Cell<unsigned short>(NFS_ADDR(AudioCallbackState().library.voiceCount)) = 0x100;
}

void SettingsView::CompactMarkers() {
    for (;;) {
        const int count = MarkerCount();
        int index = 0;
        while (index < count && Marker(static_cast<unsigned>(index)) != 0) ++index;
        if (index >= count) return;
        MarkerCount() = static_cast<unsigned char>(MarkerCount() - 1u);
        while (index < static_cast<int>(MarkerCount())) {
            Marker(static_cast<unsigned>(index)) = Marker(static_cast<unsigned>(index) + 1u);
            ++index;
        }
        // Restart at the beginning after each shift, with the latest count.
    }
}

void SettingsView::PublishRate() {
    // Every selected rate is an exact F32 input; keep the division wide until
    // its single F32 publication. Ordered comparisons leave NaNs untouched.
    long double rate = Cell<float>(NFS_ADDR(AudioSettingsState().page.format.updateRateBits));
    const long double sentinelInput = Cell<float>(NFS_ADDR(AudioSettingsState().page.format.updateRateBits));
    if (sentinelInput == -1.0L) rate = 20.0L;
    if (rate < 10.0L) rate = 10.0L;
    else if (rate > 100.0L) rate = 100.0L;
    const bool pending = Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.pendingFlags)) != 0;
    static_cast<volatile float&>(AudioUpdateRate()) = static_cast<float>(rate);
    Cell<float>(NFS_AT(bss_009C200C)) = static_cast<float>(10.0L / rate);
    if (pending && (static_cast<unsigned char>(SoundDeviceSettings::PlatformCapabilities()) & 2u) != 0) {
        auto& flags = Cell<unsigned char>(NFS_ADDR(AudioCallbackState().library.deviceFeatureFlags));
        flags = static_cast<unsigned char>(flags | 2u);
        return;
    }
    auto& flags = Cell<unsigned char>(NFS_ADDR(AudioCallbackState().library.deviceFeatureFlags));
    flags = static_cast<unsigned char>(flags & 0xfdu);
    Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.pendingFlags)) = 0;
}
} // namespace

int SoundDeviceSettings::Settle() {
    if (PublishDeviceByte(Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.deviceByte))) != 0) {
        SettingsView::Restore();
    } else {
        SettingsView::ClampFormat();
        SettingsView::CompactMarkers();
        SettingsView::PublishRate();
    }
    return 0;
}

int SoundDeviceSettings::SetOutputMode(int mode) {
    // Native ESI captures the input before the availability callback.
    __asm__ volatile("" : "+r"(mode) : : "memory");
    if (!LayoutAvailable(mode)) return -5;
    if (Cell<unsigned char>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        Cell<int>(NFS_AT(data_0090BCE4)) = mode;
    } else {
        Cell<int>(NFS_AT(bss_009C1B28)) = mode;
        Cell<int>(NFS_AT(bss_009C1B2C)) = 1;
    }
    return 0;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0081ed47, nfs::audio::SoundDeviceSettings::Settle);
NFS_DIAGNOSTIC_CODE(0x0081ed47, nfs::audio::SoundDeviceSettings::Settle);
NFS_BIND_CODE(0x0081b4ac, nfs::audio::SoundDeviceSettings::SetOutputMode);
NFS_DIAGNOSTIC_CODE(0x0081b4ac, nfs::audio::SoundDeviceSettings::SetOutputMode);
NFS_BIND_CODE(0x00822c37, nfs::audio::StorePendingDeviceByte);
NFS_DIAGNOSTIC_CODE(0x00822c37, nfs::audio::StorePendingDeviceByte);
