#pragma once
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/slider_row_list.h"

namespace nfs::frontend {
// Discovery records are owned by the screen; row data only borrows them.
struct __attribute__((may_alias)) LanServerRecord {
    LanServerRecord* next;
    LanServerRecord* previous;
    char name[0x10];
    unsigned address;
    unsigned unk_1c;
    unsigned playerCount;
};
struct __attribute__((may_alias)) LanServerSelectionScreen {
    BaseScreen base;
    SliderRowList serverRows;
    int refreshDeadline;
    void* discoveryHandle;
    unsigned discoveryWords[0x200];
    int dialogDeadline;
    void* discoveryDialog;
    OptionRowLink servers;
    unsigned unk_8f8;
    unsigned serverCount;
    char productName[0x10];

    LanServerSelectionScreen* Initialize(void* setup);
    void Destroy();
    LanServerSelectionScreen* Delete(const volatile unsigned& flags);
    static LanServerSelectionScreen* Create(void* const volatile& setup);
    void RebuildRows();
    unsigned RefreshDiscovery() __attribute__((noipa, force_align_arg_pointer));
    void HandleMessage(volatile unsigned* arguments);
private:
    enum class Credit { None, Base, Rows, Records };
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseStage(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void InitializeDiscovery();
    void OpenDiscovery();
    void ShowConnectionError();
    void RetirePreviousScreen();
    void ClearServerRecords();
    void SaveSelection(char* name);
    int AppendUniqueServers();
    void PadServerRows(int added);
    void RestoreSelection(const char* name, int added);
    void JoinSelectedServer(volatile unsigned* arguments);
    void OpenLobby(volatile unsigned* arguments);
    void ReturnToLanMenu(volatile unsigned* arguments);
    void PollDiscovery();
};
static_assert(offsetof(LanServerRecord, name) == 8);
static_assert(offsetof(LanServerRecord, address) == 0x18);
static_assert(offsetof(LanServerRecord, playerCount) == 0x20);
static_assert(sizeof(LanServerSelectionScreen) == 0x910);
static_assert(offsetof(LanServerSelectionScreen, serverRows) == 0x2c);
static_assert(offsetof(LanServerSelectionScreen, refreshDeadline) == 0xe0);
static_assert(offsetof(LanServerSelectionScreen, discoveryHandle) == 0xe4);
static_assert(offsetof(LanServerSelectionScreen, discoveryWords) == 0xe8);
static_assert(offsetof(LanServerSelectionScreen, dialogDeadline) == 0x8e8);
static_assert(offsetof(LanServerSelectionScreen, discoveryDialog) == 0x8ec);
static_assert(offsetof(LanServerSelectionScreen, servers) == 0x8f0);
static_assert(offsetof(LanServerSelectionScreen, serverCount) == 0x8fc);
static_assert(offsetof(LanServerSelectionScreen, productName) == 0x900);
} // namespace nfs::frontend
