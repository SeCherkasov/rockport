#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
// Prefixes of an in-place module image and its variable-length section records.
// These are layout views, not allocation sizes.
struct AudioModuleImage {
    unsigned char unk_00[0x0a];
    unsigned short sectionCount;
    unsigned char unk_0c[0x10];
    unsigned sectionsOffset;
    unsigned char unk_20[0x10];
    unsigned callFixupsOffset;
    unsigned pointerFixupsOffset;
    unsigned registrationsOffset;
    unsigned handle;
    int firstSlot;
    int secondSlot;
    char* name;
    int tag;
    void* next;
    void* previous;
};
struct AudioModuleSection {
    unsigned char unk_00[0x14];
    unsigned callback;
    void* context;
    unsigned char unk_1c[8];
    unsigned char namedCount;
    unsigned char unk_25[2];
    unsigned char extraCount;
    unsigned first;
    unsigned last;
    unsigned unk_30;
    unsigned instanceOffset;
    void* instances;
};
static_assert(offsetof(AudioModuleImage, sectionCount) == 0x0a);
static_assert(offsetof(AudioModuleImage, sectionsOffset) == 0x1c);
static_assert(offsetof(AudioModuleImage, callFixupsOffset) == 0x30);
static_assert(offsetof(AudioModuleImage, handle) == 0x3c);
static_assert(offsetof(AudioModuleImage, name) == 0x48);
static_assert(offsetof(AudioModuleImage, next) == 0x50);
static_assert(offsetof(AudioModuleSection, namedCount) == 0x24);
static_assert(offsetof(AudioModuleSection, instanceOffset) == 0x34);
static_assert(sizeof(AudioModuleSection) == 0x3c);

class AudioModuleRegistry {
public:
    // Cdecl native entries. Bind borrows all four caller words: module/fixups
    // become counters/base/protection output; name and tag are read late.
    static void Bind(void* module, void* fixups, const char* name, int tag);
    static int Release(unsigned handle);
    static int ReleaseAll();
    static int DestroyPending();

    static void BindIncoming(volatile unsigned* input);
    static int ReleaseIncoming(volatile unsigned* input);
};
}  // namespace nfs::audio
