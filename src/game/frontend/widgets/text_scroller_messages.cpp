#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/input/frontend_cursor.h"
#include "game/frontend/widgets/text_scroller.h"

#include "core/original.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

namespace {
int Add(int first, int second) {
    return __builtin_bit_cast(int, static_cast<unsigned>(first) +
                                  static_cast<unsigned>(second));
}

// The two inline notification paths load visibleRows before lineCount;
// UpdateScrollBar's separately compiled contract has the opposite order.
void UpdateMessageArrows(TextScroller* scroller) {
    volatile TextScroller* const fields = scroller;
    FEScrollBar* const bar = fields->scrollBar;
    if (bar == nullptr) {
        return;
    }
    const int first = Add(fields->firstRow, 1);
    const int shown = fields->visibleRows;
    const int total = fields->lineCount;
    bar->Update(shown, total, first, first);
}

void EmitScroll(TextScroller* scroller, unsigned message) {
    void* const screen = static_cast<volatile TextScroller*>(scroller)->owner;
    void* const package = *reinterpret_cast<void* const volatile*>(
        static_cast<unsigned char*>(screen) + 0x10);
    void* const stack = *reinterpret_cast<void* const volatile*>(
        NFS_AT(publishedFrontendController));
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(stack), message,
        static_cast<const char*>(static_cast<const void*>(package)), 0);
}
}  // namespace

void TextScroller::Scroll(int step) {
    volatile TextScroller* const fields = this;
    const int total = fields->lineCount;
    const int shown = fields->visibleRows;
    if (total <= shown) {
        return;
    }
    int row = Add(fields->firstRow, step);
    if (row < 0) {
        row = 0;
    } else if (Add(shown, row) >= total) {
        row = __builtin_bit_cast(int, static_cast<unsigned>(total) -
                                      static_cast<unsigned>(shown));
    }
    fields->firstRow = row;
    FillLines(row);
}

void TextScroller::UpdateScrollBar() {
    volatile TextScroller* const fields = this;
    FEScrollBar* const bar = fields->scrollBar;
    if (bar == nullptr) {
        return;
    }
    const int first = Add(fields->firstRow, 1);
    const int total = fields->lineCount;
    const int shown = fields->visibleRows;
    bar->Update(shown, total, first, first);
}

bool TextScroller::HandleMessage(unsigned message) {
    volatile TextScroller* const fields = this;
    if (message == fields->previousMessage) {
        const int total = fields->lineCount;
        const int shown = fields->visibleRows;
        if (total > shown) {
            int row = Add(fields->firstRow, -1);
            if (row < 0) {
                row = 0;
            } else if (Add(shown, row) >= total) {
                row = __builtin_bit_cast(int, static_cast<unsigned>(total) -
                                              static_cast<unsigned>(shown));
            }
            fields->firstRow = row;
            FillLines(row);
        }
        UpdateMessageArrows(this);
        return true;
    }
    if (message == fields->nextMessage) {
        Scroll(1);
        UpdateMessageArrows(this);
        return true;
    }
    if (message != 0x9803f6e2u) {
        return false;
    }
    FEScrollBar* const drag = fields->scrollBar;
    if (drag == nullptr) {
        return false;
    }
    drag->UpdatePointer();
    FEScrollBar* const currentBar = fields->scrollBar;
    int step = static_cast<volatile FEScrollBar*>(currentBar)->pendingMove;
    float counter;
    FrontendCursor::ReadWheel(&counter);
    const volatile float* const sampled = &counter;
    if (*sampled > 0.0f) {
        EmitScroll(this, 0x704u);
        step = -1;
    } else if (*sampled < 0.0f) {
        EmitScroll(this, 0x148cd7u);
        step = 1;
    } else if (step == 0x2711) {
        return false;
    } else if (step == 0x2710) {
        Scroll(fields->visibleRows);
    } else if (step == -0x2710) {
        const unsigned shown = static_cast<unsigned>(fields->visibleRows);
        Scroll(__builtin_bit_cast(int, 0u - shown));
    }
    Scroll(step);
    UpdateScrollBar();
    return true;
}

}  // namespace nfs::frontend
