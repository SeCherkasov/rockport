#include "game/frontend/widgets/festring.h"
#include "game/frontend/settings/video_settings_row.h"
#include "game/frontend/widgets/slider_control.h"

#include "core/original.h"
#include "game/frontend/widgets/fe_slider_widget.h"
#include "game/frontend/settings/option_records.h"
#include "game/render/device/render_settings_policy.h"
#include "game/frontend/screens/uioptionsscreen.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/resolutions.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
constexpr unsigned kDecrease = 0x9120409eu;
constexpr unsigned kIncrease = 0xb5971bf1u;
constexpr unsigned kDirtyText = 0x00400000u;

struct __attribute__((may_alias)) VideoStoredValues {
    unsigned char unk_00[0x28];
    unsigned scalar28;
    unsigned scalar2c;
    unsigned scalar30;
    unsigned char flag34;
    unsigned char unk_35[4];
    unsigned char flag39;
    unsigned char flag3a;
    unsigned char pair;
    unsigned char quality3c;
    unsigned char quality3d;
    unsigned char unk_3e[9];
    unsigned char flag47;
};
static_assert(offsetof(VideoStoredValues, pair) == 0x3b);
static_assert(offsetof(VideoStoredValues, flag47) == 0x47);

struct __attribute__((may_alias)) SettingsOwner {
    unsigned char unk_00[0x10];
    VideoStoredValues* values;
};
struct __attribute__((may_alias)) DisplaySelection {
    DisplaySettings* values;
    int levelOfDetail;
};
struct __attribute__((may_alias)) RowSample {
    FEToggleWidget row;
    unsigned char unk_5c[0x28];
    unsigned word;
};
static_assert(offsetof(RowSample, word) == 0x84);
struct __attribute__((may_alias)) RowLabel {
    unsigned table;
    unsigned char unk_04[0x18];
    unsigned flags;
    unsigned char unk_20[0x40];
    unsigned hash;
};
static_assert(offsetof(RowLabel, hash) == 0x60);
using KeyCallback = void NFS_THISCALL(void*, unsigned);
using DrawCallback = unsigned NFS_THISCALL(void*);
struct RowCallbacks {
    void* unk_00[3];
    DrawCallback* draw;
    void* unk_10[10];
    KeyCallback* accept;
};
static_assert(offsetof(RowCallbacks, accept) == 0x38);

volatile VideoStoredValues* CurrentSettings() {
    auto* const owner = *reinterpret_cast<SettingsOwner* volatile*>(NFS_AT(bss_0091CF90));
    return static_cast<volatile SettingsOwner*>(owner)->values;
}
volatile DisplaySelection* CurrentSelection() {
    return *reinterpret_cast<DisplaySelection* volatile*>(NFS_AT(bss_0091CA20));
}
volatile DisplaySettings* CurrentDisplay() {
    return CurrentSelection()->values;
}
volatile unsigned& Scalar(volatile VideoStoredValues* settings, VideoScalar field) {
    switch (field) {
    case VideoScalar::Field28:
        return settings->scalar28;
    case VideoScalar::Field2c:
        return settings->scalar2c;
    case VideoScalar::Field30:
        return settings->scalar30;
    }
    __builtin_unreachable();
}
volatile unsigned char& Flag(volatile VideoStoredValues* settings, VideoFlag field) {
    switch (field) {
    case VideoFlag::Field34:
        return settings->flag34;
    case VideoFlag::Field39:
        return settings->flag39;
    case VideoFlag::Field3a:
        return settings->flag3a;
    case VideoFlag::Field47:
        return settings->flag47;
    }
    __builtin_unreachable();
}
volatile unsigned char& Quality(volatile VideoStoredValues* settings, VideoQuality field) {
    return field == VideoQuality::Field3c ? settings->quality3c : settings->quality3d;
}
volatile unsigned& Detail(volatile DisplaySettings* settings, DisplayDetail field) {
    switch (field) {
    case DisplayDetail::Field08:
        return settings->unk_08;
    case DisplayDetail::Field24:
        return settings->unk_24;
    case DisplayDetail::Field44:
        return settings->unk_44;
    case DisplayDetail::Field58:
        return settings->unk_58;
    case DisplayDetail::Field68:
        return settings->unk_68;
    case DisplayDetail::Shadow:
        return settings->unk_80;
    }
    __builtin_unreachable();
}
unsigned PublishLabel(volatile RowLabel* label, unsigned hash, unsigned nullReply) {
    if (label == nullptr) {
        return nullReply;
    }
    label->flags = label->flags | kDirtyText;
    label->hash = hash;
    void* const listener = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091DD08));
    if (listener != nullptr) {
        using Notify = void NFS_THISCALL(void*, volatile RowLabel*);
        auto* const table = *reinterpret_cast<Notify***>(listener);
        table[0](listener, label);
    }
    const unsigned flags = (label->flags & ~2u) | kDirtyText;
    label->flags = flags;
    return flags;
}
// Native FILD/FSTP rounds through the current x87 control word.
inline __attribute__((always_inline)) float CountAsFloat(int count) {
    float value;
    asm volatile("fildl %[count]\n\tfstps %[value]"
                 : [value] "=m"(value)
                 : [count] "m"(count)
                 : "st", "memory");
    return value;
}
int SignedWord(unsigned word) {
    return __builtin_bit_cast(int, word);
}
}  // namespace

void VideoSettingsRow::InitializeSlider(unsigned flag, unsigned table) {
    reinterpret_cast<FESliderWidget*>(this)->Initialize(flag);
    static_cast<volatile VideoSettingsRow*>(this)->row.table = table;
}
void VideoSettingsRow::InitializeChoice(unsigned char flag, unsigned table) {
    row.Initialize(flag);
    static_cast<volatile VideoSettingsRow*>(this)->row.table = table;
}
unsigned VideoSettingsRow::SampleWord() const {
    return reinterpret_cast<const volatile RowSample*>(this)->word;
}
unsigned VideoSettingsRow::AcceptAndRedraw(unsigned key) {
    auto* const heldTable = reinterpret_cast<RowCallbacks*>(
        static_cast<volatile VideoSettingsRow*>(this)->row.table);
    static_cast<volatile VideoSettingsRow*>(this)->row.accepted = 1;
    heldTable->accept(this, key);
    auto* const freshTable = reinterpret_cast<RowCallbacks*>(
        static_cast<volatile VideoSettingsRow*>(this)->row.table);
    return freshTable->draw(this);
}
unsigned VideoSettingsRow::RedrawSlider() {
    auto* const control = &reinterpret_cast<FESliderWidget*>(this)->control;
    auto* const table = *reinterpret_cast<DrawCallback***>(control);
    return table[9](control);
}
void VideoSettingsRow::PublishTitle(unsigned name) {
    auto* const fields = static_cast<volatile VideoSettingsRow*>(this);
    PublishLabel(static_cast<RowLabel*>(fields->row.primaryElement), name, 0u);
}
unsigned VideoSettingsRow::ApplyScalar(VideoScalar field, unsigned key) {
    reinterpret_cast<FESliderWidget*>(this)->AcceptIfMatched(reinterpret_cast<void*>(key));
    volatile VideoStoredValues* const settings = CurrentSettings();
    Scalar(settings, field) = SampleWord();
    return AcceptAndRedraw(key);
}
unsigned VideoSettingsRow::ToggleFlag(VideoFlag field, unsigned key) {
    if (key == kDecrease || key == kIncrease) {
        volatile unsigned char& target = Flag(CurrentSettings(), field);
        target = target == 0u ? 1u : 0u;
    }
    return AcceptAndRedraw(key);
}
unsigned VideoSettingsRow::StepPair(unsigned key) {
    if (key == kDecrease || key == kIncrease) {
        volatile unsigned char& target = CurrentSettings()->pair;
        const unsigned char held = target;
        if (held == 0u) {
            target = 1u;
        } else if (held == 1u) {
            target = 0u;
        }
    }
    return AcceptAndRedraw(key);
}
unsigned VideoSettingsRow::CycleQuality(VideoQuality field, unsigned key) {
    volatile unsigned char& target = Quality(CurrentSettings(), field);
    int value = target;
    if (key == kDecrease) {
        if (--value < 0) {
            value = 2;
        }
    } else if (key == kIncrease) {
        if (++value > 2) {
            value = 0;
        }
    }
    target = static_cast<unsigned char>(value);
    return AcceptAndRedraw(key);
}
unsigned VideoSettingsRow::ApplyDetail(DisplayDetail field, unsigned key) {
    reinterpret_cast<FESliderWidget*>(this)->AcceptIfMatched(reinterpret_cast<void*>(key));
    // The original converts before reloading the display-selection pointer.
    const unsigned value = static_cast<unsigned>(math::IntegerConversion::ToInt32FromFloatBits(SampleWord()));
    volatile unsigned& target = Detail(CurrentDisplay(), field);
    const bool changed = target != value;
    target = value;
    const unsigned reply = AcceptAndRedraw(key);
    if (changed) {
        RedrawLevelOfDetailIfPresent();
    }
    return reply;
}
unsigned VideoSettingsRow::ChangeResolution(unsigned key) {
    // Keep the accepted runtime-resolution policy rather than restoring the
    // original six-mode table. Other row contracts retain their native widths.
    int step = 0;
    if (key == kDecrease) {
        step = -1;
    } else if (key == kIncrease) {
        step = 1;
    }
    if (step != 0) {
        volatile DisplaySettings* const settings = CurrentDisplay();
        const int count = static_cast<int>(platform::resolutions::List().size());
        int index = static_cast<int>(platform::resolutions::Normalize(settings->unk_6c));
        index = (index + step + count) % count;
        settings->unk_6c = static_cast<unsigned>(index);
    }
    return AcceptAndRedraw(key);
}
unsigned VideoSettingsRow::DrawScalar(VideoScalar field, unsigned name) {
    PublishTitle(name);
    const unsigned word = Scalar(CurrentSettings(), field);
    reinterpret_cast<FESliderWidget*>(this)->control.SetValue(word);
    return RedrawSlider();
}
unsigned VideoSettingsRow::DrawDetail(DisplayDetail field, unsigned name) {
    PublishTitle(name);
    const int value = SignedWord(Detail(CurrentDisplay(), field));
    reinterpret_cast<FESliderWidget*>(this)->control.SetValue(
        __builtin_bit_cast(unsigned, CountAsFloat(value)));
    return RedrawSlider();
}
void VideoSettingsRow::RedrawLevelOfDetailIfPresent() {
    // The published selection is the displaySettings/selection pair embedded
    // in the owning options screen. Search its live ring instead of retaining
    // a row pointer across section changes and widget destruction.
    auto* const selection = CurrentSelection();
    if (selection == nullptr || selection->values == nullptr) {
        return;
    }
    auto* const screen = reinterpret_cast<UIOptionsScreen*>(
        reinterpret_cast<unsigned char*>(const_cast<DisplaySelection*>(selection)) -
        offsetof(UIOptionsScreen, displaySettings));
    void* const sentinel = &screen->menu.itemHead;
    void* link = screen->menu.itemHead;
    while (link != sentinel) {
        auto* const candidate = reinterpret_cast<VideoSettingsRow*>(
            static_cast<unsigned char*>(link) - sizeof(void*));
        if (candidate->row.table == NFS_AT(rdata_0089B890, 0x2b0)) {
            candidate->DrawLevelOfDetail();
            return;
        }
        link = *static_cast<void**>(link);
    }
}
bool VideoSettingsRow::HasCustomLevelOfDetail() {
    const auto* const selection = CurrentSelection();
    const DisplaySettings* const current = selection->values;
    DisplaySettings preset = *current;
    render::RenderSettingsPolicy::ApplyTierDefaultsToDraft(
        preset, static_cast<unsigned>(selection->levelOfDetail));
    return !preset.Matches(current);
}
unsigned VideoSettingsRow::DrawLevelOfDetail() {
    PublishTitle(0x05a66554u);
    auto* const fields = static_cast<volatile VideoSettingsRow*>(this);
    if (HasCustomLevelOfDetail() && fields->row.primaryElement != nullptr) {
        FEString::Format(fields->row.primaryElement, "Quality (Custom)");
    }
    const int value = CurrentSelection()->levelOfDetail;
    reinterpret_cast<FESliderWidget*>(this)->control.SetValue(
        __builtin_bit_cast(unsigned, static_cast<float>(value)));
    return RedrawSlider();
}
unsigned VideoSettingsRow::DrawSliderName(unsigned name) {
    PublishTitle(name);
    return RedrawSlider();
}
unsigned VideoSettingsRow::DrawQuality(VideoQuality field, unsigned name) {
    PublishTitle(name);
    const unsigned value = Quality(CurrentSettings(), field);
    const unsigned hash = value == 0u ? 0xf75595f2u
        : value == 1u ? 0xf4b00e99u : value == 2u ? 0x70dfe5c2u : 0u;
    // DEC/DEC leaves this opaque EAX on the native null-secondary path.
    const unsigned nullReply = value <= 2u ? 0u : value - 2u;
    auto* const fields = static_cast<volatile VideoSettingsRow*>(this);
    return PublishLabel(static_cast<RowLabel*>(fields->row.secondaryElement), hash, nullReply);
}
void VideoSettingsRow::DrawResolution() {
    PublishTitle(0xc96d57c9u);
    const auto mode = platform::resolutions::Get(CurrentDisplay()->unk_6c);
    auto* const fields = static_cast<volatile VideoSettingsRow*>(this);
    if (fields->row.secondaryElement != nullptr) {
        ::nfs::frontend::FEString::Format(fields->row.secondaryElement, "%ux%u", mode.width, mode.height);
    }
}
unsigned VideoSettingsRow::ConfigureLevelOfDetail() {
    const float value = CountAsFloat(CurrentSelection()->levelOfDetail);
    auto* const control = &reinterpret_cast<FESliderWidget*>(this)->control;
    using Setup = unsigned NFS_THISCALL(void*, float, float, float, float, float);
    auto* const table = *reinterpret_cast<Setup***>(control);
    return table[4](control, 1.0f, 5.0f, 1.0f, value, 160.0f);
}
unsigned VideoSettingsRow::ConfigureShadowDetail() {
    const float value = CountAsFloat(SignedWord(CurrentDisplay()->unk_80));
    auto* const control = &reinterpret_cast<FESliderWidget*>(this)->control;
    using Setup = unsigned NFS_THISCALL(void*, float, float, float, float, float);
    auto* const table = *reinterpret_cast<Setup***>(control);
    const int maximum = *reinterpret_cast<volatile int*>(NFS_AT(data_009018B8));
    return table[4](control, 0.0f, CountAsFloat(maximum), 1.0f, value, 160.0f);
}
}  // namespace nfs::frontend
