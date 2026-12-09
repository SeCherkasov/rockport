#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/sound_settings_page.h"
#include "game/audio/device/sound_device_settings.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
constinit AudioSettingsPageStorage audioSettingsPageStorage{};

namespace {
template <class T> volatile T& Cell(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

constexpr auto kSnapshotSource = &audioSettingsPageStorage.page;
static_assert(sizeof(AudioSettingsSnapshot) == SoundSettingsPage::ByteCount);

void CopyWords(void* destination, const void* source, unsigned count) {
    // Forward REP MOVSD also preserves native overlapping-buffer behavior.
    __asm__ volatile("rep movsl"
        : "+D"(destination), "+S"(source), "+c"(count) : : "memory");
}

struct SettingsStorage {
    static volatile int& Initialized() { return Cell<int>(NFS_AT(bss_009C1FE0)); }
    static volatile int& Status() { return Cell<int>(NFS_AT(bss_009C1FE4)); }
    static void* Format() { return &AudioSettingsState().page.format; }
    static void* Extension() { return &AudioSettingsState().page.extension; }
    static void* Backup() { return &AudioSettingsState().backup; }

    static void SaveFormat() { CopyWords(Backup(), Format(), 0x27); }
    static void SeedDefaults() {
        Cell<unsigned short>(NFS_ADDR(AudioSettingsState().page.format.entryCount)) = 0x10;
        Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.level)) = 0x5a;
        Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.setupGroups)) = 1;
        Cell<unsigned char>(NFS_ADDR(AudioSettingsState().page.format.mixerMode)) = 0;
        Cell<unsigned>(NFS_ADDR(AudioSettingsState().page.format.updateRateBits)) = 0xbf800000u;
    }
    static void PrepareOnce() {
        if (Initialized() != 0) return;
        SeedDefaults();
        SaveFormat();
        if (SoundSettingsPage::ReadIdentityState() != 1u)
            Status() = SoundSettingsPage::PrepareDefault();
        Initialized() = 1;
    }
};

__attribute__((noipa, optimize("no-omit-frame-pointer")))
int ClearAndPrepare(unsigned char* layout) {
    unsigned char* cursor = layout;
    int status;
    unsigned heldLayout;
    // 81ED1D..2F captures the SECOND incoming word, pushes that held pointer,
    // then clears its two DWORDs and byte before calling Setup. In particular,
    // the argument already exists when a caller aliases it with those stores.
    __asm__ volatile(
        "movl %[layout], %%esi\n\t"
        "pushl %%esi\n\t"
        "xorl %%eax, %%eax\n\t"
        "stosl\n\tstosl\n\tstosb\n\t"
        "call %P[setup]\n\t"
        "addl $4, %%esp"
        : "=&a"(status), "+D"(cursor), "=&S"(heldLayout)
        : [layout] "m"(layout),
          [setup] "i"(::nfs::Named<int(unsigned char*)>(&SoundSettingsPage::PrepareIdentity))
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return status;
}
} // namespace

__attribute__((noipa, optimize("no-omit-frame-pointer")))
int SoundSettingsPage::SnapshotIncoming(const volatile unsigned* words) {
    SettingsStorage::PrepareOnce();
    void* destination;
    const void* source;
    unsigned count;
    int status;
    // 81E698 loads the actual caller slot only AFTER preparation callbacks.
    // The status is then held across REP MOVSD, including page/status aliases.
    __asm__ volatile(
        "movl %[incoming], %%edi\n\t"
        "movl %[statusCell], %%eax\n\t"
        "movl %[page], %%esi\n\t"
        "movl $0x33, %%ecx\n\t"
        "rep movsl"
        : "=&D"(destination), "=&S"(source), "=&c"(count), "=&a"(status)
        : [incoming] "m"(words[0]), [statusCell] "m"(SettingsStorage::Status()),
          [page] "i"(kSnapshotSource)
        : "memory");
    return status;
}

__attribute__((naked, noipa))
int SoundSettingsPage::Snapshot(void*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [run] "i"(&SoundSettingsPage::SnapshotIncoming) : "memory");
}

int SoundSettingsPage::Adopt(void* source) {
    const auto* const page = static_cast<const AudioSettingsSnapshot*>(source);
    CopyWords(SettingsStorage::Format(), &page->format, 0x27);
    CopyWords(SettingsStorage::Extension(), &page->extension, 5);
    SoundDeviceSettings::Settle();
    SettingsStorage::SaveFormat();
    return 0;
}

int SoundSettingsPage::PrepareLayout(unsigned char*, unsigned char* layout) {
    const int status = ClearAndPrepare(layout);
    return status < 0 ? status : 0;
}

int SoundSettingsPage::PrepareDefault() {
    const int status = PrepareIdentity(nullptr);
    return status < 0 ? status : 0;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0081e639, nfs::audio::SoundSettingsPage::Snapshot);
NFS_DIAGNOSTIC_CODE(0x0081e639, nfs::audio::SoundSettingsPage::Snapshot);
NFS_BIND_CODE(0x0081e6ae, nfs::audio::SoundSettingsPage::Adopt);
NFS_DIAGNOSTIC_CODE(0x0081e6ae, nfs::audio::SoundSettingsPage::Adopt);
NFS_BIND_CODE(0x0081ed1c, nfs::audio::SoundSettingsPage::PrepareLayout);
NFS_DIAGNOSTIC_CODE(0x0081ed1c, nfs::audio::SoundSettingsPage::PrepareLayout);
NFS_BIND_CODE(0x0081ed38, nfs::audio::SoundSettingsPage::PrepareDefault);
NFS_DIAGNOSTIC_CODE(0x0081ed38, nfs::audio::SoundSettingsPage::PrepareDefault);
