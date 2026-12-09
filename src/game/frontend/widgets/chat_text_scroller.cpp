#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/widgets/chat_text_scroller.h"
#include "core/hook.h"
#include "game/frontend/text/fewidestring.h"
#include "core/original.h"

namespace nfs::str {
unsigned Length(const char* text);
}
namespace nfs::frontend {
void WidenBounded_519fc0(unsigned short* out, const char* text, unsigned room);

// Invocation-local window borrows the original narrow text through publication.
struct ChatTextScroller::TextWindow {
    char* cursor;
    unsigned span;
};

__attribute__((noipa, force_align_arg_pointer))
void ChatTextScroller::LocateTextWindow(TextWindow& window) {
    char* const base = text;
    char* const end = base + ::nfs::str::Length(base);
    char* cursor = end;
    if (end > base) {
        int seen = 0;
        do {
            if (cursor[-1] == '\n') {
                ++seen;
                if (seen > lineOffset) {
                    break;
                }
            }
            --cursor;
        } while (cursor > base);
    }
    char* scan = cursor;
    int breaks = 0;
    while (scan < end) {
        const char one = *scan;
        ++scan;
        if (one == '\n') {
            ++breaks;
            if (breaks >= 2) {
                break;
            }
        }
    }
    const unsigned span = static_cast<unsigned>(scan - cursor);
    window.cursor = cursor;
    window.span = span;
}

__attribute__((noipa, force_align_arg_pointer))
void ChatTextScroller::PublishTextWindow(const TextWindow& window) {
    char* const cursor = window.cursor;
    const unsigned span = window.span;
    void* const room = reinterpret_cast<FEWideString*>(
        static_cast<char*>(textWidget) + 0x64)->ReserveBuffer(span + 1u);
    ::nfs::frontend::WidenBounded_519fc0(static_cast<unsigned short*>(room),
                                         cursor, span);
    // Both callbacks can replace the widget; use its current value for flags.
    *reinterpret_cast<unsigned*>(static_cast<char*>(textWidget) + 0x1c) |= 0x400002u;
}

__attribute__((noipa, force_align_arg_pointer))
void ChatTextScroller::UpdateArrows() {
    const int total = totalLines;
    int first = total - lineOffset + 1;
    if (first < 1) {
        first = 1;
    }
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(reinterpret_cast<unsigned char*>(this) + 0x8)->Update(
        2, total, first, -1);
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL ChatTextScroller::Reflow(ChatTextScroller* self) {
    if (self->textWidget == nullptr) {
        return;
    }
    TextWindow window;
    self->LocateTextWindow(window);
    self->PublishTextWindow(window);
    self->UpdateArrows();
}

__attribute__((noipa, force_align_arg_pointer))
void ChatTextScroller::DetachSelection(void* selection) {
    if (selection == nullptr) {
        return;
    }
    void* const node = static_cast<::nfs::frontend::FEObject*>(selection)->FindScript(reinterpret_cast<const void*>(0x0280164fu));
    if (node == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(selection)->MakeScriptCurrent(node, 0);
    *reinterpret_cast<unsigned*>(static_cast<char*>(node) + 0x10) = 0;
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL ChatTextScroller::StepForward(ChatTextScroller* self) {
    if (self->lineOffset >= self->totalLines) {
        return;
    }
    DetachSelection(self->forwardSelection);
    self->lineOffset = self->lineOffset + 1;
    Reflow(self);
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL ChatTextScroller::StepBack(ChatTextScroller* self) {
    if (self->lineOffset <= 2) {
        return;
    }
    DetachSelection(self->backSelection);
    self->lineOffset = self->lineOffset - 1;
    Reflow(self);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00522e50, nfs::frontend::ChatTextScroller::Reflow);
NFS_DIAGNOSTIC_CODE(0x00522e50, nfs::frontend::ChatTextScroller::Reflow);
NFS_BIND_CODE(0x00522f60, nfs::frontend::ChatTextScroller::StepForward);
NFS_DIAGNOSTIC_CODE(0x00522f60, nfs::frontend::ChatTextScroller::StepForward);
NFS_BIND_CODE(0x00522fb0, nfs::frontend::ChatTextScroller::StepBack);
NFS_DIAGNOSTIC_CODE(0x00522fb0, nfs::frontend::ChatTextScroller::StepBack);
