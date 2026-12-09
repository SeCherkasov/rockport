#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// The 0x38-byte embedded reader used by the rival, main and milestone screens.
// This is its observed prefix, not evidence for a separate allocation size.
struct __attribute__((may_alias)) RapSheetRivalStreamer {
    unsigned table;
    unsigned state;
    unsigned char inRace;
    unsigned char memoryReady;
    unsigned char unk_0a[2];
    void* owner;
    unsigned rivalIndex;
    unsigned pendingIndex;
    unsigned char busy;
    unsigned char unk_19[3];
    int pendingRequests;
    unsigned textureKeys[3];
    void* portrait;
    void* description;
    void* extra;

    RapSheetRivalStreamer* Initialize(void* package, unsigned char racing);
    void Destroy();
    RapSheetRivalStreamer* Delete(const volatile unsigned& flags);
    void SetRival(unsigned index, void* portraitWidget, void* descriptionWidget,
                  void* extraWidget);
    int CalculateTextures(unsigned* output, int index);
    void LoadTextures();
    void ReloadTextures();
    void CompleteTextures();
    static void PackReady(void* reader);
    static void MemoryReady(void* reader);
    static void TextureReady(void* reader);

private:
    void NotifyWidget(unsigned message);
    static void PublishTexture(void* widget, unsigned texture, bool holdFlags);
};
static_assert(sizeof(RapSheetRivalStreamer) == 0x38);
static_assert(offsetof(RapSheetRivalStreamer, owner) == 0x0c);
static_assert(offsetof(RapSheetRivalStreamer, rivalIndex) == 0x10);
static_assert(offsetof(RapSheetRivalStreamer, pendingIndex) == 0x14);
static_assert(offsetof(RapSheetRivalStreamer, busy) == 0x18);
static_assert(offsetof(RapSheetRivalStreamer, pendingRequests) == 0x1c);
static_assert(offsetof(RapSheetRivalStreamer, textureKeys) == 0x20);
static_assert(offsetof(RapSheetRivalStreamer, portrait) == 0x2c);
static_assert(offsetof(RapSheetRivalStreamer, description) == 0x30);
static_assert(offsetof(RapSheetRivalStreamer, extra) == 0x34);

}  // namespace nfs::frontend
