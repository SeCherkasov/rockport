#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::frontend {

// Embedded chat state: constructed at Class_0089EC78 + 0xE4 by 0x00539810.
// OnlineGameRoomScreen supplies the same 0x1080-byte region. The slider and
// remaining widget bookkeeping stay opaque; construction and reflow
// share the font, width bits and text flags at the established offsets.
struct __attribute__((may_alias)) ChatTextScroller {
    void* forwardSelection;
    void* backSelection;
    unsigned char unk_08[0x5c];
    void* textWidget;
    void* font;
    unsigned lineWidthBits;
    unsigned textFlags;
    int lineOffset;
    int totalLines;
    char text[0x1004];

    static ChatTextScroller* NFS_THISCALL Construct(ChatTextScroller* self,
                                                   const char* packageName);

    static void NFS_THISCALL Reflow(ChatTextScroller* self);
    static void NFS_THISCALL StepForward(ChatTextScroller* self);
    static void NFS_THISCALL StepBack(ChatTextScroller* self);

private:
    void* ResolveChatWidgets(const char* packageName);
    void InitializeTextWidget(void* widget);

    struct TextWindow;
    void LocateTextWindow(TextWindow& window);
    void PublishTextWindow(const TextWindow& window);
    void UpdateArrows();
    static void DetachSelection(void* selection);
};

static_assert(sizeof(ChatTextScroller) == 0x1080);
static_assert(offsetof(ChatTextScroller, forwardSelection) == 0);
static_assert(offsetof(ChatTextScroller, backSelection) == 4);
static_assert(offsetof(ChatTextScroller, textWidget) == 0x64);
static_assert(offsetof(ChatTextScroller, font) == 0x68);
static_assert(offsetof(ChatTextScroller, lineWidthBits) == 0x6c);
static_assert(offsetof(ChatTextScroller, textFlags) == 0x70);
static_assert(offsetof(ChatTextScroller, lineOffset) == 0x74);
static_assert(offsetof(ChatTextScroller, totalLines) == 0x78);
static_assert(offsetof(ChatTextScroller, text) == 0x7c);

}  // namespace nfs::frontend
