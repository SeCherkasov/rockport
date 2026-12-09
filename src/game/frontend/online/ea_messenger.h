#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "game/frontend/widgets/festring.h"

namespace nfs::frontend {

// Native 563C06 allocates 0x1B4. The list adopts its rows and roster data;
// the package widgets below are borrowed and are never deleted here.
struct __attribute__((may_alias)) OnlineEAMessenger {
    enum class Category : unsigned { All, Challenges, Friends, Blocked, Flag14 };
    BaseScreen base;
    void* pendingDialog;
    unsigned char unk_30;
    unsigned char returnPending;
    unsigned char unk_32[2];
    int recordCount;
    unsigned unk_38;
    unsigned unk_3c;
    unsigned char searchDialogOpen;
    unsigned char unk_41[3];
    SliderRowList roster;
    unsigned char hasMail;
    unsigned char unk_f9[3];
    int category;
    int recordCursor;
    int visibleCount;
    int firstRecord;
    unsigned char shownOnReturn;
    unsigned char hasChallenge;
    unsigned char unk_10e[2];
    FEString rowText;
    void* previousRowWidget;
    void* nextRowWidget;
    void* previousCategoryWidget;
    void* nextCategoryWidget;
    void* searchWidget;
    void* inviteWidget;
    void* selectedWidget;
    void* acceptWidget;
    unsigned char refreshPending;
    unsigned char unk_1a9[3];
    int refreshTick;
    int onlineChallengeCount;

    OnlineEAMessenger* Initialize(void* setup);
    void Destroy();
    OnlineEAMessenger* Delete(const volatile unsigned& flags);
    static OnlineEAMessenger* Create(void* const volatile& setup);
    bool ValidateSearch();
    void CountOnline();
    void BuildRows();
    void PublishCategory();
    void* NextRecord(OptionSessionSummary* const volatile& output);
    void* RebuildRoster(const volatile unsigned& announce);
    void PublishStatus(volatile unsigned& index, const volatile OptionSessionSummary& record);
    void PublishSelection(const volatile OptionSessionSummary& record);
    void Invite(unsigned char online);
    void Search(const char* name);
    void CompleteSearch(const volatile unsigned* arguments);
    void ApplyMouseChoice();
    void Notify(volatile unsigned* arguments);

private:
    struct Lifetime;
    struct Factory;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseStage(void*);
    static void Unwind(void*);
    static void CreateBody(void*);
    static void ReleaseAllocation(void*);
};
static_assert(sizeof(OnlineEAMessenger) == 0x1B4);
static_assert(offsetof(OnlineEAMessenger, pendingDialog) == 0x2C);
static_assert(offsetof(OnlineEAMessenger, roster) == 0x44);
static_assert(offsetof(OnlineEAMessenger, hasMail) == 0xF8);
static_assert(offsetof(OnlineEAMessenger, category) == 0xFC);
static_assert(offsetof(OnlineEAMessenger, visibleCount) == 0x104);
static_assert(offsetof(OnlineEAMessenger, rowText) == 0x110);
static_assert(offsetof(OnlineEAMessenger, previousRowWidget) == 0x188);
static_assert(offsetof(OnlineEAMessenger, refreshTick) == 0x1AC);
void NFS_THISCALL PublishMessengerStatus(OnlineEAMessenger* screen, unsigned index, OptionSessionSummary record);
void NFS_THISCALL PublishMessengerSelection(OnlineEAMessenger* screen, OptionSessionSummary record);
} // namespace nfs::frontend
