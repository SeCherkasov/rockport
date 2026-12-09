#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/text_scroller.h"
#include "game/frontend/widgets/fe_scroll_bar.h"

namespace nfs::frontend {

// The only record prefix read by this screen; no complete record size is claimed.
struct __attribute__((may_alias)) SMSMessageRecord {
    unsigned char caller;
    unsigned char flags;
};

// Native table 0x89b208, allocation 0xe0 bytes (factory 0x570e40).
struct __attribute__((may_alias)) SMSMessageScreen {
    BaseScreen base;
    TextScroller text;
    FEScrollBar scrollBar;
    SMSMessageRecord* message;

    SMSMessageScreen* Initialize(void* volatile& setupCell);
    void Destroy();
    SMSMessageScreen* Delete(const volatile unsigned& flags);
    static SMSMessageScreen* Create(void* const volatile& setupCell);
    void RefreshText();
    void PublishHeader();
    void HandleMessage(unsigned message);

private:
    enum class Credit { None, Base, Text };
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseStage(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    static void PublishSoundState(void* volatile& allocationCell, unsigned enabled);
    static void StopSpeech();
    void ConfigureSound(unsigned enabled);
    void* FindWidget(const char* package, unsigned key);
    void ShowDeleteDialog();
};

static_assert(sizeof(SMSMessageScreen) == 0xe0);
static_assert(offsetof(SMSMessageScreen, text) == 0x2c);
static_assert(offsetof(SMSMessageScreen, text) + offsetof(TextScroller, scrollBar) == 0x34);
static_assert(offsetof(SMSMessageScreen, scrollBar) == 0x80);
static_assert(offsetof(SMSMessageScreen, message) == 0xdc);
} // namespace nfs::frontend
