#include "game/frontend/widgets/tuning_slider.h"
#include "game/frontend/widgets/fe_toggle_widget.h"

#include "core/original.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {

struct Construction {
    TuningSlider* slider;
    const volatile unsigned* setting;
    const volatile unsigned* caption;
    const volatile unsigned* unkDc;
    const volatile unsigned char* enabled;
    volatile int stage = -1;
};

void UnwindConstruction(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    auto* const fields = static_cast<volatile TuningSlider*>(construction.slider);
    if (construction.stage >= 2) {
        construction.stage = 1;
        construction.slider->right.Destroy();
    }
    if (construction.stage >= 1) {
        construction.stage = 0;
        construction.slider->left.Destroy();
    }
    if (construction.stage >= 0) {
        construction.stage = -1;
        fields->table = NFS_AT(rdata_0089B890);
    }
}

void InitializeSlider(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    TuningSlider* const slider = construction.slider;
    reinterpret_cast<FEToggleWidget*>(slider)->Initialize(1);
    auto* const fields = static_cast<volatile TuningSlider*>(slider);
    fields->table = NFS_AT(rdata_008A1490, 0xb8);
    construction.stage = 0;
    slider->left.Initialize();
    slider->right.Initialize();
    // 589E81..589EA3: these incoming cells remain live through initialization.
    const unsigned caption = *construction.caption;
    const unsigned unkDc = *construction.unkDc;
    fields->captionKey = caption;
    const unsigned char enabled = *construction.enabled;
    fields->unkDcWord = unkDc;
    const unsigned setting = *construction.setting;
    fields->enabled = enabled;
    fields->settingWord = setting;
    const unsigned table = fields->table;
    using Notify = void NFS_THISCALL(void*, unsigned);
    construction.stage = 2;
    fields->accepted = 1;
    auto* const notify =
        *reinterpret_cast<Notify* const volatile*>(table + 0x38);
    notify(slider, 0);
    construction.stage = -1;
}

}  // namespace

void TuningSlider::Initialize(unsigned setting, unsigned caption, unsigned unkDc,
                              unsigned char enabledByte) {
    InitializeBorrowed(&setting, &caption, &unkDc, &enabledByte);
}

void TuningSlider::InitializeBorrowed(
    const volatile unsigned* setting, const volatile unsigned* caption,
    const volatile unsigned* unkDc, const volatile unsigned char* enabledByte) {
    Construction construction{this, setting, caption, unkDc, enabledByte};
    platform::RunWithRuntimeCleanup(
        InitializeSlider, UnwindConstruction, &construction);
}

void TuningSlider::Destroy() {
    auto* const fields = static_cast<volatile TuningSlider*>(this);
    right.Destroy();
    left.Destroy();
    fields->table = NFS_AT(rdata_0089B890);
}

TuningSlider* TuningSlider::Delete(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(this);
    }
    return this;
}

void NFS_STDCALL TuningSlider::CheckMouse(unsigned, unsigned, unsigned) {}

void TuningSlider::Position() {}

TuningSlider* NFS_THISCALL TuningSlider::InitializeStorage(
    TuningSlider* slider, unsigned setting, unsigned caption, unsigned unkDc,
    unsigned char enabledByte) {
    slider->InitializeBorrowed(&setting, &caption, &unkDc, &enabledByte);
    return slider;
}

void NFS_THISCALL TuningSlider::DestroyStorage(TuningSlider* slider) {
    slider->Destroy();
}

TuningSlider* NFS_THISCALL TuningSlider::DeleteStorage(
    TuningSlider* slider, unsigned flags) {
    return slider->Delete(reinterpret_cast<const volatile unsigned char*>(&flags));
}

void NFS_THISCALL TuningSlider::RefreshStorage(TuningSlider* slider) {
    slider->Refresh();
}

void NFS_THISCALL TuningSlider::PositionStorage(TuningSlider* slider) {
    slider->Position();
}

void NFS_THISCALL TuningSlider::FocusStorage(
    TuningSlider* slider, unsigned contextWord) {
    slider->Focus(contextWord);
}

void NFS_THISCALL TuningSlider::UnsetFocusStorage(TuningSlider* slider) {
    slider->UnsetFocus();
}

void* NFS_THISCALL TuningSlider::ResolveGroupStorage(
    TuningSlider* slider, const char* package, const void* rawKey) {
    return slider->ResolveGroup(package, rawKey);
}

void NFS_THISCALL TuningSlider::InitializeArrowsStorage(
    TuningSlider* slider, void* package, const char* stem) {
    slider->InitializeArrowsBorrowed(&package, stem);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00589db0, nfs::frontend::TuningSlider::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x00589db0, nfs::frontend::TuningSlider::InitializeStorage);
NFS_BIND_CODE(0x00589ed0, nfs::frontend::TuningSlider::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x00589ed0, nfs::frontend::TuningSlider::DeleteStorage);
NFS_BIND_CODE(0x00589ef0, nfs::frontend::TuningSlider::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x00589ef0, nfs::frontend::TuningSlider::DestroyStorage);
NFS_BIND_CODE(0x00575cb0, nfs::frontend::TuningSlider::CheckMouse);
NFS_DIAGNOSTIC_CODE(0x00575cb0, nfs::frontend::TuningSlider::CheckMouse);
NFS_BIND_CODE(0x00575cc0, nfs::frontend::TuningSlider::RefreshStorage);
NFS_DIAGNOSTIC_CODE(0x00575cc0, nfs::frontend::TuningSlider::RefreshStorage);
NFS_BIND_CODE(0x00575d70, nfs::frontend::TuningSlider::PositionStorage);
NFS_DIAGNOSTIC_CODE(0x00575d70, nfs::frontend::TuningSlider::PositionStorage);
NFS_BIND_CODE(0x00575d80, nfs::frontend::TuningSlider::FocusStorage);
NFS_DIAGNOSTIC_CODE(0x00575d80, nfs::frontend::TuningSlider::FocusStorage);
NFS_BIND_CODE(0x00575dd0, nfs::frontend::TuningSlider::UnsetFocusStorage);
NFS_DIAGNOSTIC_CODE(0x00575dd0, nfs::frontend::TuningSlider::UnsetFocusStorage);
NFS_BIND_CODE(0x00575e30, nfs::frontend::TuningSlider::ResolveGroupStorage);
NFS_DIAGNOSTIC_CODE(0x00575e30, nfs::frontend::TuningSlider::ResolveGroupStorage);
NFS_BIND_CODE(0x00575e50, nfs::frontend::TuningSlider::InitializeArrowsStorage);
NFS_DIAGNOSTIC_CODE(0x00575e50, nfs::frontend::TuningSlider::InitializeArrowsStorage);
