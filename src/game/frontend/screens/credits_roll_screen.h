#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/text/unicode_file.h"

namespace nfs::frontend {

// The prefix used by Notify533030 only. Allocation, construction, the full
// object size and destruction are not established by this behavior owner.
struct __attribute__((may_alias)) CreditsRollScreen {
    unsigned char unk_00[0x10];
    const char* volatile package;
    unsigned char unk_14[4];
    void* volatile objectTree;
    unsigned char unk_1c[0x10];
    unsigned char volatile rolling;
    unsigned char unk_2d[3];
    void* volatile areaTemplate;
    unsigned char unk_34[4];
    void* volatile parkedNode;
    UnicodeFile text;

    static void NFS_THISCALL __attribute__((naked, noipa)) Notify(
        CreditsRollScreen* screen, unsigned message, void* payload,
        unsigned second, unsigned third);

private:
    static void __attribute__((noipa)) Route(
        CreditsRollScreen* screen, unsigned message, const volatile unsigned* incoming);
    static bool IsEndGameRoll();
    static void BroadcastRollStarted();
    void LoadText();
    void AdvanceLine();
    void FinishRoll();
    void RetireParkedNode();
};
static_assert(offsetof(CreditsRollScreen, package) == 0x10);
static_assert(offsetof(CreditsRollScreen, objectTree) == 0x18);
static_assert(offsetof(CreditsRollScreen, rolling) == 0x2c);
static_assert(offsetof(CreditsRollScreen, areaTemplate) == 0x30);
static_assert(offsetof(CreditsRollScreen, parkedNode) == 0x38);
static_assert(offsetof(CreditsRollScreen, text) == 0x3c);

}  // namespace nfs::frontend
