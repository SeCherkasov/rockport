#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/settings/audio_settings_row.h"
#include "game/frontend/widgets/slider_control.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int NFS_THISCALL Bind_4aecb0(void* self, void* block, unsigned value);
}

namespace nfs::frontend {
namespace {
constexpr unsigned kDecrease = 0x9120409eu;
constexpr unsigned kIncrease = 0xb5971bf1u;
constexpr unsigned kDirtyText = 0x00400000u;
constexpr unsigned kOff = 0x70dfe5c2u;
constexpr unsigned kOn = 0x417b2604u;

struct __attribute__((may_alias)) AudioSettingsValues {
    unsigned char unk_00[0x4c];
    unsigned volumeWords[7];
    unsigned char unk_68[8];
    unsigned outputMode;
    unsigned unknownToggle;
    unsigned eaTraxMusicMode;
};
static_assert(offsetof(AudioSettingsValues, volumeWords) == 0x4c);
static_assert(offsetof(AudioSettingsValues, outputMode) == 0x70);
static_assert(offsetof(AudioSettingsValues, unknownToggle) == 0x74);
static_assert(offsetof(AudioSettingsValues, eaTraxMusicMode) == 0x78);

struct __attribute__((may_alias)) SettingsOwner {
    unsigned char unk_00[0x10];
    AudioSettingsValues* values;
};

struct __attribute__((may_alias)) AudioRowLabel {
    unsigned table;
    unsigned char unk_04[0x18];
    unsigned flags;
    unsigned char unk_20[0x40];
    unsigned textHash;
};
static_assert(offsetof(AudioRowLabel, flags) == 0x1c);
static_assert(offsetof(AudioRowLabel, textHash) == 0x60);

struct __attribute__((may_alias)) VolumeRowSample {
    FEToggleWidget row;
    unsigned char unk_5c[0x28];
    unsigned word;
};
static_assert(offsetof(VolumeRowSample, word) == 0x84);

using KeyCallback = void NFS_THISCALL(void*, unsigned);
using DrawCallback = unsigned NFS_THISCALL(void*);
struct RowCallbacks {
    void* destroy;
    void* action;
    void* prepare;
    DrawCallback* draw;
    void* unk_10[10];
    KeyCallback* accept;
};
static_assert(offsetof(RowCallbacks, draw) == 0xc);
static_assert(offsetof(RowCallbacks, accept) == 0x38);

volatile AudioSettingsValues* CurrentSettings() {
    auto* const owner =
        *reinterpret_cast<SettingsOwner* volatile*>(NFS_AT(bss_0091CF90));
    return static_cast<volatile SettingsOwner*>(owner)->values;
}

unsigned PublishLabel(volatile AudioRowLabel* label, unsigned hash) {
    if (label == nullptr) {
        return hash;
    }
    label->flags = label->flags | kDirtyText;
    label->textHash = hash;
    void* const listener =
        *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091DD08));
    if (listener != nullptr) {
        using Notify = void NFS_THISCALL(void*, volatile AudioRowLabel*);
        auto* const table = *reinterpret_cast<Notify***>(listener);
        table[0](listener, label);
    }
    const unsigned flags = (label->flags & ~2u) | kDirtyText;
    label->flags = flags;
    return flags;
}

// Preserve FLD/FABS/FCOMP and the unordered branch before reading the current
// settings owner. The intermediate is extended precision, not a second F32.
inline __attribute__((always_inline)) long double FrontendMusicValue(unsigned word) {
    long double value;
    const auto& threshold =
        *reinterpret_cast<volatile float*>(NFS_AT(earlySharedFloat0p001));
    const auto& replacement =
        *reinterpret_cast<volatile float*>(NFS_AT(sharedFloatZero));
    asm volatile(
        "flds %[word]\n\t"
        "fld %%st(0)\n\t"
        "fchs\n\t"
        "fabs\n\t"
        "fcomps %[threshold]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jp 1f\n\t"
        "fstp %%st(0)\n\t"
        "flds %[replacement]\n\t"
        "1: fstpt %[value]"
        : [value] "=m"(value)
        : [word] "m"(word), [threshold] "m"(threshold),
          [replacement] "m"(replacement)
        : "ax", "st", "st(1)", "cc", "memory");
    return value;
}
}  // namespace

FESliderWidget* AudioSettingsRow::VolumeWidget() {
    return reinterpret_cast<FESliderWidget*>(this);
}

unsigned AudioSettingsRow::VolumeWord() const {
    // The original MOV transfers the F32 bits without arithmetic.
    return reinterpret_cast<const volatile VolumeRowSample*>(this)->word;
}

void AudioSettingsRow::InitializeVolume(unsigned table) {
    VolumeWidget()->Initialize(1u);
    static_cast<volatile AudioSettingsRow*>(this)->row.table = table;
}

void AudioSettingsRow::InitializeChoice(unsigned table) {
    row.Initialize(1u);
    static_cast<volatile AudioSettingsRow*>(this)->row.table = table;
}

unsigned AudioSettingsRow::AcceptAndRedraw(unsigned key) {
    auto* const heldTable = reinterpret_cast<RowCallbacks*>(
        static_cast<volatile AudioSettingsRow*>(this)->row.table);
    static_cast<volatile AudioSettingsRow*>(this)->row.accepted = 1;
    heldTable->accept(this, key);
    auto* const freshTable = reinterpret_cast<RowCallbacks*>(
        static_cast<volatile AudioSettingsRow*>(this)->row.table);
    return freshTable->draw(this);
}

unsigned AudioSettingsRow::ApplyVolume(AudioVolumeChannel channel, unsigned key) {
    VolumeWidget()->AcceptIfMatched(reinterpret_cast<void*>(key));
    const unsigned index = static_cast<unsigned>(channel);
    if (channel == AudioVolumeChannel::FrontendMusic) {
        const long double value = FrontendMusicValue(VolumeWord());
        volatile AudioSettingsValues* const settings = CurrentSettings();
        asm volatile("fldt %[value]\n\tfstps %[target]"
                     : [target] "=m"(settings->volumeWords[index])
                     : [value] "m"(value)
                     : "st", "memory");
    } else {
        volatile AudioSettingsValues* const settings = CurrentSettings();
        settings->volumeWords[index] = VolumeWord();
    }
    volatile AudioSettingsValues* const freshSettings = CurrentSettings();
    const unsigned freshWord = VolumeWord();
    void* const audio = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    ::nfs::audio::Bind_4aecb0(audio,
        const_cast<unsigned*>(&freshSettings->volumeWords[0]), freshWord);
    return AcceptAndRedraw(key);
}

unsigned AudioSettingsRow::Toggle(AudioBoolean setting, unsigned key) {
    if (key == kDecrease || key == kIncrease) {
        volatile AudioSettingsValues* const settings = CurrentSettings();
        volatile unsigned& target = setting == AudioBoolean::EaTraxMusicMode
            ? settings->eaTraxMusicMode : settings->unknownToggle;
        const unsigned held = target;
        target = held == 0u ? 1u : 0u;
    }
    return AcceptAndRedraw(key);
}

unsigned AudioSettingsRow::CycleOutputMode(unsigned key) {
    volatile AudioSettingsValues* const settings = CurrentSettings();
    unsigned value = settings->outputMode;
    if (key == kDecrease) {
        value -= 1u;
        if ((value & 0x80000000u) != 0u) {
            value = 1u;
        }
    } else if (key == kIncrease) {
        value += 1u;
        if ((value & 0x80000000u) == 0u && value > 1u) {
            value = 0u;
        }
    }
    settings->outputMode = value;
    return AcceptAndRedraw(key);
}

unsigned AudioSettingsRow::DrawVolume(AudioVolumeChannel channel, unsigned name) {
    auto* const fields = static_cast<volatile AudioSettingsRow*>(this);
    PublishLabel(static_cast<AudioRowLabel*>(fields->row.primaryElement), name);
    const unsigned word = CurrentSettings()->volumeWords[static_cast<unsigned>(channel)];
    auto* const control = &VolumeWidget()->control;
    control->SetValue(word);
    auto* const table = *reinterpret_cast<DrawCallback***>(control);
    return table[9](control);
}

unsigned AudioSettingsRow::DrawBoolean(AudioBoolean setting, unsigned name) {
    auto* const fields = static_cast<volatile AudioSettingsRow*>(this);
    PublishLabel(static_cast<AudioRowLabel*>(fields->row.primaryElement), name);
    volatile AudioSettingsValues* const settings = CurrentSettings();
    const unsigned value = setting == AudioBoolean::EaTraxMusicMode
        ? settings->eaTraxMusicMode : settings->unknownToggle;
    auto* const label = static_cast<AudioRowLabel*>(fields->row.secondaryElement);
    return PublishLabel(label, value != 0u ? kOn : kOff);
}

unsigned AudioSettingsRow::DrawOutputMode() {
    auto* const fields = static_cast<volatile AudioSettingsRow*>(this);
    PublishLabel(static_cast<AudioRowLabel*>(fields->row.primaryElement), 0x2881ab87u);
    const unsigned mode = CurrentSettings()->outputMode;
    const unsigned hash = mode == 0u ? 0xc50fa35fu
        : mode == 1u ? 0x55da8bf8u : 0u;
    auto* const label = static_cast<AudioRowLabel*>(fields->row.secondaryElement);
    return PublishLabel(label, hash);
}
}  // namespace nfs::frontend
