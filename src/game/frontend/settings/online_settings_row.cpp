#include "game/frontend/settings/online_settings_row.h"
#include "game/frontend/widgets/slider_control.h"

#include "core/original.h"
#include "game/frontend/widgets/fe_slider_widget.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
constexpr unsigned kDecrease = 0x9120409eu;
constexpr unsigned kIncrease = 0xb5971bf1u;
constexpr unsigned kDirtyText = 0x00400000u;

struct __attribute__((may_alias)) OnlineSettingsOwner {
    unsigned char unk_00[0x174];
    unsigned char field174;
    unsigned char badConnectionWarning;
};
static_assert(offsetof(OnlineSettingsOwner, field174) == 0x174);
static_assert(offsetof(OnlineSettingsOwner, badConnectionWarning) == 0x175);

struct __attribute__((may_alias)) SessionValues {
    unsigned char unk_00[0x10];
    int count;
};
struct __attribute__((may_alias)) SessionSelection {
    SessionValues* values;
};
static_assert(offsetof(SessionValues, count) == 0x10);

struct __attribute__((may_alias)) RowLabel {
    unsigned table;
    unsigned char unk_04[0x18];
    unsigned flags;
    unsigned char unk_20[0x40];
    unsigned textHash;
};
static_assert(offsetof(RowLabel, flags) == 0x1c);
static_assert(offsetof(RowLabel, textHash) == 0x60);

using KeyCallback = void NFS_THISCALL(void*, unsigned);
using DrawCallback = unsigned NFS_THISCALL(void*);
using ConfigureCallback = unsigned NFS_THISCALL(void*, float, float, float,
                                               float, float);
struct RowCallbacks {
    void* unk_00[3];
    DrawCallback* draw;
    void* unk_10[10];
    KeyCallback* accept;
};
static_assert(offsetof(RowCallbacks, draw) == 0x0c);
static_assert(offsetof(RowCallbacks, accept) == 0x38);

volatile OnlineSettingsOwner* CurrentOwner() {
    return *reinterpret_cast<OnlineSettingsOwner* volatile*>(NFS_AT(bss_0091CF90));
}

volatile unsigned char& StoredFlag(volatile OnlineSettingsOwner* owner,
                                  OnlineOptionFlag field) {
    return field == OnlineOptionFlag::BadConnectionWarning
        ? owner->badConnectionWarning : owner->field174;
}

volatile SessionValues* CurrentSession() {
    auto* const selection =
        *reinterpret_cast<SessionSelection* volatile*>(NFS_AT(bss_0091CA20));
    return static_cast<volatile SessionSelection*>(selection)->values;
}

// The listener's accepted signature is void. Only the raw draw compatibility
// result retains its physical EAX; no semantic result is assigned to that word.
unsigned NotifyLabel(volatile RowLabel* label, unsigned opaqueEax) {
    void* const listener = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091DD08));
    if (listener != nullptr) {
        using Notify = void NFS_THISCALL(void*, volatile RowLabel*);
        auto* const table = *reinterpret_cast<Notify***>(listener);
        table[0](listener, label);
        asm volatile("" : "=a"(opaqueEax) : : "memory");
    }
    return opaqueEax;
}

unsigned PublishLabel(volatile RowLabel* label, unsigned hash, unsigned opaqueEax,
                       bool hashFirst, bool returnFlags) {
    if (label == nullptr) {
        return opaqueEax;
    }
    if (hashFirst) {
        label->textHash = hash;
        label->flags = label->flags | kDirtyText;
    } else {
        label->flags = label->flags | kDirtyText;
        label->textHash = hash;
    }
    opaqueEax = NotifyLabel(label, opaqueEax);
    const unsigned flags = (label->flags & ~2u) | kDirtyText;
    label->flags = flags;
    return returnFlags ? flags : opaqueEax;
}

// The raw MOV AL changes no upper bits of the draw's physical reply.
unsigned ReplaceLowByte(unsigned opaqueEax, unsigned char value) {
    return (opaqueEax & 0xffffff00u) | value;
}

inline __attribute__((always_inline)) float CountAsFloat(int count) {
    float value;
    asm volatile("fildl %[count]\n\tfstps %[value]"
                 : [value] "=m"(value)
                 : [count] "m"(count)
                 : "st", "memory");
    return value;
}
}  // namespace

unsigned OnlineSettingsRow::AcceptAndRedraw(unsigned key) {
    auto* const fields = static_cast<volatile OnlineSettingsRow*>(this);
    auto* const heldTable = reinterpret_cast<RowCallbacks*>(fields->row.table);
    fields->row.accepted = 1;
    heldTable->accept(this, key);
    auto* const freshTable = reinterpret_cast<RowCallbacks*>(fields->row.table);
    return freshTable->draw(this);
}

unsigned OnlineSettingsRow::ToggleStoredFlag(OnlineOptionFlag field, unsigned key) {
    if (key == kDecrease || key == kIncrease) {
        volatile unsigned char& target = StoredFlag(CurrentOwner(), field);
        target = target == 0u ? 1u : 0u;
    }
    return AcceptAndRedraw(key);
}

unsigned OnlineSettingsRow::PublishTitleOpaque(unsigned title, unsigned incomingEax) {
    auto* const fields = static_cast<volatile OnlineSettingsRow*>(this);
    auto* const label = static_cast<RowLabel*>(fields->row.primaryElement);
    return PublishLabel(label, title, incomingEax, false, false);
}

unsigned OnlineSettingsRow::DrawStoredFlagOpaque(OnlineOptionFlag field,
                                                 unsigned incomingEax) {
    const unsigned title = field == OnlineOptionFlag::BadConnectionWarning
        ? 0xd1009b34u : 0x0b660729u;
    unsigned opaqueEax = PublishTitleOpaque(title, incomingEax);
    const unsigned char value = StoredFlag(CurrentOwner(), field);
    opaqueEax = ReplaceLowByte(opaqueEax, value);
    auto* const fields = static_cast<volatile OnlineSettingsRow*>(this);
    auto* const label = static_cast<RowLabel*>(fields->row.secondaryElement);
    return PublishLabel(label, value != 0u ? 0x417b2604u : 0x70dfe5c2u,
                        opaqueEax, false, value == 0u);
}

unsigned OnlineSettingsRow::DrawConnectionStateOpaque(unsigned incomingEax) {
    unsigned opaqueEax = PublishTitleOpaque(0x7bf4e178u, incomingEax);
    const unsigned char state =
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CA28));
    opaqueEax = ReplaceLowByte(opaqueEax, state);
    auto* const fields = static_cast<volatile OnlineSettingsRow*>(this);
    auto* const label = static_cast<RowLabel*>(fields->row.secondaryElement);
    return PublishLabel(label, state != 0u ? 0x70e01038u : 0x417b25e4u,
                        opaqueEax, true, true);
}

unsigned OnlineSettingsRow::ApplySessionCount(unsigned key) {
    auto* const slider = reinterpret_cast<FESliderWidget*>(this);
    slider->AcceptIfMatched(reinterpret_cast<void*>(key));
    const unsigned word = static_cast<volatile FESliderWidget*>(slider)->control.valueWord;
    const int count = math::IntegerConversion::ToInt32FromFloatBits(word);
    CurrentSession()->count = count;
    return AcceptAndRedraw(key);
}

unsigned OnlineSettingsRow::DrawSessionCount() {
    PublishTitleOpaque(0x18eebc5eu, 0u);
    const int count = CurrentSession()->count;
    const float value = CountAsFloat(count);
    auto* const control = &reinterpret_cast<FESliderWidget*>(this)->control;
    control->SetValue(__builtin_bit_cast(unsigned, value));
    auto* const table = reinterpret_cast<DrawCallback**>(
        static_cast<volatile SliderControl*>(control)->table);
    return table[9](control);
}

unsigned OnlineSettingsRow::SetUpSessionCount() {
    const int count = CurrentSession()->count;
    long double wide;
    asm volatile("fildl %[count]\n\tfstpt %[wide]"
                 : [wide] "=m"(wide)
                 : [count] "m"(count)
                 : "st", "memory");
    auto* const control = &reinterpret_cast<FESliderWidget*>(this)->control;
    auto* const heldTable = reinterpret_cast<ConfigureCallback**>(
        static_cast<volatile SliderControl*>(control)->table);
    float value;
    asm volatile("fldt %[wide]\n\tfstps %[value]"
                 : [value] "=m"(value)
                 : [wide] "m"(wide)
                 : "st", "memory");
    return heldTable[4](control, 0.0f, 1.0f, 1.0f, value, 160.0f);
}
}  // namespace nfs::frontend
