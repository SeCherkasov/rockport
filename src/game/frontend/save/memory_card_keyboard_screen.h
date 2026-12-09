#pragma once

#include "game/frontend/screens/base_screen.h"
#include <cstddef>

namespace nfs::frontend {

// Proven prefix through +0x3C for table 89B660, not an allocation-size claim.
struct __attribute__((may_alias)) MemoryCardKeyboardScreen {
    BaseScreen base;
    void* messageBlurb;
    void* keyboardPanel;
    void* messageShadow;
    void* leftSummary;
    void* rightSummary;

    MemoryCardKeyboardScreen* Initialize(void* setup);
    void Setup();
    void ShowKeyboard();
    void Notify(volatile unsigned* arguments);
    void Abort();

private:
    struct Construction;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void* ResolveObject(const char* package, unsigned key);
    static void RestartScript(void* object, unsigned key);
    void ClearSummaryEntry(unsigned collection);
    void ClearKeyboardScript();
};

static_assert(offsetof(MemoryCardKeyboardScreen, base) == 0);
static_assert(offsetof(MemoryCardKeyboardScreen, messageBlurb) == 0x2c);
static_assert(offsetof(MemoryCardKeyboardScreen, keyboardPanel) == 0x30);
static_assert(offsetof(MemoryCardKeyboardScreen, messageShadow) == 0x34);
static_assert(offsetof(MemoryCardKeyboardScreen, leftSummary) == 0x38);
static_assert(offsetof(MemoryCardKeyboardScreen, rightSummary) == 0x3c);

}  // namespace nfs::frontend
