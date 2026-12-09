#include "game/frontend/widgets/fe_toggle_widget.h"

#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

namespace nfs::frontend {
void ClearSubtree(void* element);
void MarkSubtree(void* element);
void SelectAttachedByKey_515e90(const char* name, const void* key);

namespace {

// 514d10 has a void subject API. Native script/focus entries forward its EAX.
// This cdecl bridge forwards the three words and captures that register before
// any C++ field loads or optional-frame tests can reuse it.
__attribute__((naked)) unsigned ScriptRegisterWord(void*, unsigned) {
    __asm__ volatile(
        "push $1\n\t"
        "push 0xc(%%esp)\n\t"
        "push 0xc(%%esp)\n\t"
        "mov " NFS_ASM_IMM(0) ", %%eax\n\t"
        "call *%%eax\n\t"
        NFS_THUNK_DROP_3
        "ret"
        :: "i"(0x00514d10u));
    __builtin_unreachable();
}

}  // namespace

// One dispatch pipeline serves the void subject methods and the physical EAX
// transport. The word has no semantic interpretation outside the ABI entry.
unsigned FEToggleWidget::ApplyScriptWithReply(unsigned script) {
    auto* const fields = static_cast<volatile FEToggleWidget*>(this);
    ScriptRegisterWord(fields->primaryElement, script);
    ScriptRegisterWord(fields->secondaryElement, script);
    ScriptRegisterWord(fields->firstEndCap, script);
    const unsigned last = ScriptRegisterWord(fields->secondEndCap, script);
    void* const frame = fields->frame;
    if (frame != nullptr) {
        return ScriptRegisterWord(frame, script);
    }
    return last;
}

void FEToggleWidget::SetScript(unsigned script) {
    ApplyScriptWithReply(script);
}

void FEToggleWidget::Hide() {
    auto* const fields = static_cast<volatile FEToggleWidget*>(this);
    ClearSubtree(fields->primaryElement);
    ClearSubtree(fields->secondaryElement);
    ClearSubtree(fields->firstEndCap);
    ClearSubtree(fields->secondEndCap);
    void* const frame = fields->frame;
    if (frame != nullptr) {
        ClearSubtree(frame);
    }
}

void FEToggleWidget::Show() {
    auto* const fields = static_cast<volatile FEToggleWidget*>(this);
    MarkSubtree(fields->primaryElement);
    MarkSubtree(fields->secondaryElement);
    MarkSubtree(fields->firstEndCap);
    MarkSubtree(fields->secondEndCap);
    void* const frame = fields->frame;
    if (frame != nullptr) {
        MarkSubtree(frame);
    }
}

unsigned FEToggleWidget::FocusWithReply(const char* name) {
    auto* const fields = static_cast<volatile FEToggleWidget*>(this);
    void* const primary = fields->primaryElement;
    const void* const key =
        *reinterpret_cast<const void* const volatile*>(
            static_cast<const unsigned char*>(primary) + 0x10);
    SelectAttachedByKey_515e90(name, key);
    return ApplyScriptWithReply(0x249db7b7u);
}

void FEToggleWidget::Focus(const char* name) {
    FocusWithReply(name);
}

unsigned FEToggleWidget::UnfocusWithReply() {
    return ApplyScriptWithReply(0x7ab5521au);
}

void FEToggleWidget::Unfocus() {
    UnfocusWithReply();
}

void FEToggleWidget::Reset() {
    const unsigned key = ::nfs::str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1448)));
    auto* const fields = static_cast<volatile FEToggleWidget*>(this);
    fields->greyScript = key;
    const unsigned script = fields->activeScript;
    fields->stateFlag = 1;
    SetScript(script);
}

void FEToggleWidget::SetGrey() {
    const unsigned key = ::nfs::str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0BAC, 4)));
    auto* const fields = static_cast<volatile FEToggleWidget*>(this);
    fields->greyScript = key;
    fields->stateFlag = 0;
    SetScript(key);
}

}  // namespace nfs::frontend
