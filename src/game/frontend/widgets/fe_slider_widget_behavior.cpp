#include "game/frontend/widgets/fe_slider_widget.h"
#include "game/frontend/widgets/feobject.h"

#include "core/original.h"

namespace nfs::frontend {
void ClearSubtree(void* node);
void MarkSubtree(void* node);

void FESliderWidget::Hide() {
    volatile FESliderWidget* const fields = this;
    ClearSubtree(fields->knob);
    ClearSubtree(fields->firstEndCap);
    ClearSubtree(fields->secondEndCap);
    fields->control.Dispatch().setHidden(&control, 1);
    void* const optionalFrame = fields->frame;
    if (optionalFrame != nullptr) {
        ClearSubtree(optionalFrame);
    }
}

void FESliderWidget::Show() {
    volatile FESliderWidget* const fields = this;
    MarkSubtree(fields->knob);
    MarkSubtree(fields->firstEndCap);
    MarkSubtree(fields->secondEndCap);
    fields->control.Dispatch().setHidden(&control, 0);
    void* const optionalFrame = fields->frame;
    if (optionalFrame != nullptr) {
        MarkSubtree(optionalFrame);
    }
}

void FESliderWidget::Focus(const char* package) {
    volatile FESliderWidget* const fields = this;
    using CurrentButton = void(const char*, unsigned);
    const auto* const focusedKnob =
        static_cast<const volatile unsigned*>(fields->knob);
    const unsigned buttonKey = focusedKnob[4];
    ::nfs::CodeAt<CurrentButton>(0x00515e90u)(package, buttonKey);
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(fields->knob), 0x249db7b7u, 1);
    fields->control.Dispatch().highlight(&control);
    void* const optionalFrame = fields->frame;
    if (optionalFrame != nullptr) {
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(optionalFrame), 0x249db7b7u, 1);
    }
}

void FESliderWidget::PlayScript() {
    volatile FESliderWidget* const fields = this;
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(fields->knob), 0x7ab5521au, 1);
    fields->control.Dispatch().unhighlight(&control);
    void* const optionalFrame = fields->frame;
    if (optionalFrame != nullptr) {
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(optionalFrame), 0x7ab5521au, 1);
    }
}

void FESliderWidget::AcceptIfMatched(void* subject) {
    volatile FESliderWidget* const fields = this;
    const bool result = fields->control.Dispatch().step(
        &control, reinterpret_cast<unsigned>(subject));
    if (result == 0) {
        fields->accepted = 0;
        return;
    }
    const auto* const table =
        reinterpret_cast<const volatile unsigned*>(fields->table);
    using AcceptSubject = void NFS_THISCALL(void*, void*);
    reinterpret_cast<AcceptSubject*>(table[14])(this, subject);
    fields->accepted = 1;
}

}  // namespace nfs::frontend
