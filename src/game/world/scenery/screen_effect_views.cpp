#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/scenery/screen_effect_views.h"

#include "core/hook.h"
#include "core/fill.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <cstddef>

namespace nfs::world {

namespace {
// Only the enable byte and borrowed controller participate in this service.
struct __attribute__((may_alias)) ScreenEffectView {
    unsigned char unk_00[8];
    unsigned char enabled;
    unsigned char unk_09[0x5b];
    ScreenEffectFrame* controller;
    unsigned char unk_68[8];
};
static_assert(sizeof(ScreenEffectView) == 0x70);
static_assert(offsetof(ScreenEffectView, controller) == 0x64);
static_assert(sizeof(ScreenEffectFrame) == 0x1e8);
static_assert(sizeof(ScreenEffectPaletteInput) == 4);
static_assert(sizeof(ScreenEffectSubmissionInput) == 16);

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

typedef unsigned AliasWord __attribute__((may_alias));

void ClearPositiveZero(float& value) {
    // Native reset publishes positive-zero bits without using the x87 stack.
    *reinterpret_cast<volatile AliasWord*>(&value) = 0u;
}

void ResetSlot(ScreenEffectSlot& slot) {
    auto& fields = static_cast<volatile ScreenEffectSlot&>(slot);
    ClearPositiveZero(slot.values[0]);
    ClearPositiveZero(slot.values[1]);
    ClearPositiveZero(slot.values[2]);
    ClearPositiveZero(slot.values[3]);
    // The unknown 56-byte payload is cleared as fourteen raw DWORDs. Preserve
    // the final value/notice stores after that payload, as in 72A935..72A966.
    auto* const payload = reinterpret_cast<volatile AliasWord*>(slot.unk_14);
    for (unsigned word = 0; word != 14; ++word) payload[word] = 0;
    ClearPositiveZero(slot.values[4]);
    fields.notice = nullptr;
}

PaletteEffectRuntimePrefix& FirstPalette() {
    return *reinterpret_cast<PaletteEffectRuntimePrefix*>(NFS_AT(bss_00993F60));
}
} // namespace

void ScreenEffectFrame::Reset() {
    auto& fields = static_cast<volatile ScreenEffectRuntimePrefix&>(*this);
    ClearPositiveZero(accumulator);
    for (unsigned index = 0; index != kScreenEffectSlotCount; ++index) {
        fields.records[index].active = 0;
        ResetSlot(slots[index]);
        fields.counters[index] = 0;
    }
}

// Borrow the F32 value so the native front does not add an eager float-copy
// rounding/NaN transport before the accumulator's existing addition.
[[gnu::noipa]] void ScreenEffectFrame::Advance(const float& seconds) {
    auto& frame = static_cast<volatile ScreenEffectRuntimePrefix&>(*this);
    frame.accumulator = seconds + frame.accumulator;
    for (unsigned index = 0; index != kScreenEffectSlotCount; ++index) {
        auto& record = frame.records[index];
        if (record.active != 1u) continue;
        record.elapsed = record.elapsed + 1u;
        const unsigned kind = record.kind;
        if (kind == 0u || kind == 2u) {
            record.active = 0;
            frame.counters[index] = 0;
        }
    }
}

void ScreenEffectFrame::PublishPaletteSlot(unsigned index, unsigned kind) {
    auto* owner = this;
    auto* record = &records[index];
    auto* slot = &slots[index];
    // Native retains these addresses across the notice callback.
    __asm__ volatile("" : "+r"(owner), "+r"(record), "+r"(slot) : : "memory");
    auto& state = *static_cast<volatile ScreenEffectRecord*>(record);
    auto& effect = *static_cast<volatile ScreenEffectSlot*>(slot);
    ScreenEffectNotice* const notice = effect.notice;
    state.active = 1u;
    if (notice) notice(index, owner);
    else state.kind = kind;
    // The post-callback value is fresh; unordered does not retire the slot.
    const float threshold = *reinterpret_cast<const float*>(NFS_AT(earlySharedFloat0p01));
    if (effect.values[4] < threshold) state.active = 0;
}

void ScreenEffectFrame::ApplyPalette(PaletteEffectRuntimePrefix& palette) {
    ScreenEffectPaletteInput incoming{&palette};
    ApplyIncomingPalette(incoming);
}

[[gnu::noipa]] void ScreenEffectFrame::ApplyIncomingPalette(volatile ScreenEffectPaletteInput& incoming) {
    auto* owner = this;
    auto* heldPalette = incoming.palette;
    __asm__ volatile("" : "+r"(owner), "+r"(heldPalette) : : "memory");
    int position = 0;
    while (position < kPaletteEffectCapacity &&
           position < static_cast<volatile PaletteEffectRuntimePrefix&>(*incoming.palette).count) {
        auto& palette = *static_cast<volatile PaletteEffectRuntimePrefix*>(heldPalette);
        const unsigned kind = palette.kinds[position];
        const unsigned index = palette.indices[position];
        if (index >= kScreenEffectSlotCount) {
            ++position;
            continue;
        }
        const float* const values = heldPalette->effects[position].values;
        if (values) ::nfs::CopyWords(owner->slots[index].values, values, 0x14u);
        static_cast<volatile ScreenEffectRuntimePrefix&>(*owner).counters[index] = 1u;
        owner->PublishPaletteSlot(index, kind);
        ++position;
    }
}

void ScreenEffectFrame::RemovePalette(PaletteEffectRuntimePrefix& palette) {
    auto* owner = this;
    auto* heldPalette = &palette;
    __asm__ volatile("" : "+r"(owner), "+r"(heldPalette) : : "memory");
    int position = 0;
    auto& list = *static_cast<volatile PaletteEffectRuntimePrefix*>(heldPalette);
    while (position < kPaletteEffectCapacity && position < list.count) {
        const unsigned index = list.indices[position];
        if (index >= kScreenEffectSlotCount) {
            ++position;
            continue;
        }
        auto& frame = *static_cast<volatile ScreenEffectRuntimePrefix*>(owner);
        frame.records[index].active = 0;
        frame.counters[index] = 0;
        ++position;
    }
}

void ScreenEffectFrame::Submit(unsigned index, const float* values, unsigned replace, unsigned kind) {
    ScreenEffectSubmissionInput incoming{index, values, replace, kind};
    SubmitIncoming(incoming);
}

[[gnu::noipa]] void ScreenEffectFrame::SubmitIncoming(volatile ScreenEffectSubmissionInput& incoming) {
    const unsigned replace = incoming.replace;
    const unsigned index = incoming.index;
    if (index >= kScreenEffectSlotCount) return;
    auto* owner = this;
    __asm__ volatile("" : "+r"(owner) : : "memory");
    auto& frame = *static_cast<volatile ScreenEffectRuntimePrefix*>(owner);
    if (replace) {
        const float* const values = incoming.values;
        if (values) ::nfs::CopyWords(owner->slots[index].values, values, 0x14u);
        frame.counters[index] = 1u;
    } else {
        const unsigned count = frame.counters[index] + 1u;
        frame.counters[index] = count;
        const long double numerator = static_cast<long double>(frame.counters[index]);
        // 72534E publishes the denominator into original S+4. Values can alias
        // this cell; fetch their pointer only after this publication.
        incoming.index = count + 1u;
        const long double kept = numerator / static_cast<long double>(incoming.index);
        const long double fresh = *reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface)) - kept;
        const volatile float* const values = incoming.values;
        for (unsigned component = 0; component != 5; ++component) {
            auto& destination = frame.slots[index].values[component];
            destination = static_cast<float>(fresh * values[component] + kept * destination);
        }
    }
    auto* record = &owner->records[index];
    auto* slot = &owner->slots[index];
    __asm__ volatile("" : "+r"(owner), "+r"(record), "+r"(slot) : : "memory");
    auto& state = *static_cast<volatile ScreenEffectRecord*>(record);
    auto& effect = *static_cast<volatile ScreenEffectSlot*>(slot);
    ScreenEffectNotice* const notice = effect.notice;
    state.active = 1u;
    if (notice) notice(index, owner);
    else state.kind = incoming.kind; // Native reads kind only after filling the slot.
    if (effect.values[4] < *reinterpret_cast<const float*>(NFS_AT(earlySharedFloat0p01))) {
        state.active = 0u;
    }
}

void ScreenEffectFrame::RetireSlot(unsigned index) {
    if (index >= kScreenEffectSlotCount) return;
    auto& frame = static_cast<volatile ScreenEffectRuntimePrefix&>(*this);
    frame.records[index].active = 0u;
    frame.counters[index] = 0u;
}

void ScreenEffectFrame::SetKind(unsigned index, unsigned kind) {
    if (index < kScreenEffectSlotCount) {
        static_cast<volatile ScreenEffectRuntimePrefix&>(*this).records[index].kind = kind;
    }
}

unsigned ScreenEffectFrame::Kind(unsigned index) const {
    if (index >= kScreenEffectSlotCount) return 0u;
    return static_cast<const volatile ScreenEffectRuntimePrefix&>(*this).records[index].kind;
}

void ScreenEffectFrame::StoreParameter(unsigned slot, const float& value, unsigned parameter) {
    // This original selector addresses the raw parameter area beginning +54,
    // not the leading five blend values. Preserve its DWORD wrap arithmetic.
    const unsigned address = reinterpret_cast<unsigned>(this) + 0x54u +
        (slot * 20u + parameter) * 4u;
    auto& destination = *reinterpret_cast<volatile float*>(address);
    // 725254/725262 explicitly transport F32 through x87, including NaNs.
    __asm__ volatile("flds %1\n\tfstps %0" : "=m"(destination) : "m"(value) : "st", "memory");
}

namespace {
struct __attribute__((may_alias)) ScreenEffectTintSource {
    unsigned char unk_00[0x290];
    float level;
    unsigned char unk_294[0x34a8 - 0x294];
    unsigned first;
    unsigned second;
    unsigned third;
};
struct __attribute__((may_alias)) ScreenEffectTintView {
    unsigned char unk_00[0x64];
    ScreenEffectFrame* controller;
    ScreenEffectTintSource* source;
};
static_assert(offsetof(ScreenEffectTintSource, first) == 0x34a8);
static_assert(offsetof(ScreenEffectTintView, source) == 0x68);
} // namespace

void ScreenEffectViews::ApplyVehicleTint(void* view) {
    auto& fields = *static_cast<volatile ScreenEffectTintView*>(view);
    auto* const source = fields.source;
    const float level = source ? static_cast<volatile ScreenEffectTintSource&>(*source).level : 0.0f;
    if (!(level > 0.0f)) return; // Native also leaves on unordered.
    // Only these six words are initialized in 725580. The opaque payload is
    // copied as bytes by Submit's replacement path; do not invent its values.
    ScreenEffectSlot effect;
    auto& tint = *static_cast<volatile ScreenEffectTintSource*>(source);
    effect.values[0] = static_cast<float>(tint.first);
    effect.values[1] = static_cast<float>(tint.second);
    effect.values[2] = static_cast<float>(tint.third);
    effect.values[3] = 128.0f;
    effect.values[4] = level;
    effect.notice = nullptr;
    fields.controller->Submit(0u, effect.values, 1u, 0u);
}

void ScreenEffectViews::Update() {
    unsigned viewAddress = NFS_AT(bss_00919650);
    for (unsigned index = 0; index != 2; ++index, viewAddress += sizeof(ScreenEffectView)) {
        auto& view = *reinterpret_cast<volatile ScreenEffectView*>(viewAddress);
        if (!view.enabled) continue;
        // Native 72AA7F transports exactly F32 bits 3D088889 (one thirtieth).
        view.controller->Advance(1.0f / 30.0f);
        if (Global<unsigned>(NFS_AT(bss_009A3AB8)) != 0) {
            auto* const freshController = view.controller;
            Global<unsigned>(NFS_AT(bss_009A3AB8)) = 0;
            freshController->ApplyPalette(FirstPalette());
        }
    }
}

ScreenEffectFrame* NFS_THISCALL ResetScreenEffectFrame(ScreenEffectFrame* self) {
    self->Reset();
    return self;
}

void NFS_THISCALL AdvanceScreenEffectFrame(ScreenEffectFrame* self, float seconds) {
    self->Advance(seconds);
}

namespace {
[[gnu::noipa]] void ApplyIncoming(ScreenEffectFrame* self, volatile ScreenEffectPaletteInput* incoming) {
    self->ApplyIncomingPalette(*incoming);
}
} // namespace

[[gnu::naked, gnu::noipa]] void NFS_THISCALL ApplyScreenEffectPalette(ScreenEffectFrame*, PaletteEffectRuntimePrefix*) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[apply]\n\taddl $8,%%esp\n\t"
        "leave\n\t.cfi_def_cfa %%esp,4\n\t.cfi_restore %%ebp\n\t"
        "ret $4\n\t"
        : : [apply] "i" (&ApplyIncoming)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void NFS_THISCALL RemoveScreenEffectPalette(ScreenEffectFrame* self, PaletteEffectRuntimePrefix* palette) {
    self->RemovePalette(*palette);
}

namespace {
[[gnu::noipa]] void SubmitIncoming(ScreenEffectFrame* self, volatile ScreenEffectSubmissionInput* incoming) {
    self->SubmitIncoming(*incoming);
}
} // namespace

[[gnu::naked, gnu::noipa]] void NFS_THISCALL SubmitScreenEffect(ScreenEffectFrame*, unsigned, const float*, unsigned, unsigned) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[submit]\n\taddl $8,%%esp\n\t"
        "leave\n\t.cfi_def_cfa %%esp,4\n\t.cfi_restore %%ebp\n\t"
        "ret $16\n\t"
        : : [submit] "i" (&SubmitIncoming)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void NFS_THISCALL RetireScreenEffectSlot(ScreenEffectFrame* self, unsigned index) {
    self->RetireSlot(index);
}
void NFS_THISCALL SetScreenEffectKind(ScreenEffectFrame* self, unsigned index, unsigned kind) {
    self->SetKind(index, kind);
}
unsigned NFS_THISCALL GetScreenEffectKind(ScreenEffectFrame* self, unsigned index) {
    return self->Kind(index);
}
void NFS_THISCALL StoreScreenEffectParameter(ScreenEffectFrame* self, unsigned slot, float value, unsigned parameter) {
    self->StoreParameter(slot, value, parameter);
}

// These stack-neutral compatibility entries retain the caller-visible rewrite
// of its physical S+4 cell. A private C++ outgoing copy would lose that alias.
#define SCREEN_PALETTE_ENTRY(target) \
    __asm__ volatile( \
        "imull $0x10c,4(%%esp),%%eax\n\t" \
        "leal %c[palette](%%eax),%%eax\n\t" \
        "movl %%eax,4(%%esp)\n\t" \
        "jmp %P[callee]\n\t" \
        : : [palette] "i" (::nfs::copy::raw::bss_00993F60), \
            [callee] "i" (&target) : "eax", "cc", "memory")

[[gnu::naked, gnu::noipa]] void NFS_THISCALL ActivateScreenEffectPalette(ScreenEffectFrame*, int) {
    SCREEN_PALETTE_ENTRY(ApplyScreenEffectPalette);
}
[[gnu::naked, gnu::noipa]] void NFS_THISCALL DeactivateScreenEffectPalette(ScreenEffectFrame*, int) {
    SCREEN_PALETTE_ENTRY(RemoveScreenEffectPalette);
}
#undef SCREEN_PALETTE_ENTRY
} // namespace nfs::world

NFS_BIND_CODE(0x0072a900, nfs::world::ResetScreenEffectFrame);
NFS_DIAGNOSTIC_CODE(0x0072a900, nfs::world::ResetScreenEffectFrame);
NFS_BIND_CODE(0x0072aa30, nfs::world::ActivateScreenEffectPalette);
NFS_DIAGNOSTIC_CODE(0x0072aa30, nfs::world::ActivateScreenEffectPalette);
NFS_BIND_CODE(0x0072aa50, nfs::world::DeactivateScreenEffectPalette);
NFS_DIAGNOSTIC_CODE(0x0072aa50, nfs::world::DeactivateScreenEffectPalette);
NFS_BIND_CODE(0x0072aa70, nfs::world::ScreenEffectViews::Update);
NFS_DIAGNOSTIC_CODE(0x0072aa70, nfs::world::ScreenEffectViews::Update);

NFS_BIND_CODE(0x007252a0, nfs::world::AdvanceScreenEffectFrame);
NFS_DIAGNOSTIC_CODE(0x007252a0, nfs::world::AdvanceScreenEffectFrame);
NFS_BIND_CODE(0x00725410, nfs::world::ApplyScreenEffectPalette);
NFS_DIAGNOSTIC_CODE(0x00725410, nfs::world::ApplyScreenEffectPalette);
NFS_BIND_CODE(0x007254f0, nfs::world::RemoveScreenEffectPalette);
NFS_DIAGNOSTIC_CODE(0x007254f0, nfs::world::RemoveScreenEffectPalette);

NFS_BIND_CODE(0x007252f0, nfs::world::SubmitScreenEffect);
NFS_DIAGNOSTIC_CODE(0x007252f0, nfs::world::SubmitScreenEffect);
NFS_BIND_CODE(0x00725230, nfs::world::RetireScreenEffectSlot);
NFS_DIAGNOSTIC_CODE(0x00725230, nfs::world::RetireScreenEffectSlot);
NFS_BIND_CODE(0x00725250, nfs::world::StoreScreenEffectParameter);
NFS_DIAGNOSTIC_CODE(0x00725250, nfs::world::StoreScreenEffectParameter);
NFS_BIND_CODE(0x00725270, nfs::world::SetScreenEffectKind);
NFS_DIAGNOSTIC_CODE(0x00725270, nfs::world::SetScreenEffectKind);
NFS_BIND_CODE(0x00725290, nfs::world::GetScreenEffectKind);
NFS_DIAGNOSTIC_CODE(0x00725290, nfs::world::GetScreenEffectKind);
NFS_BIND_CODE(0x00725580, nfs::world::ScreenEffectViews::ApplyVehicleTint);
NFS_DIAGNOSTIC_CODE(0x00725580, nfs::world::ScreenEffectViews::ApplyVehicleTint);
