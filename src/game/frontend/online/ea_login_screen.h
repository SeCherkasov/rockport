#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/slider_row_list.h"

namespace nfs::frontend {

// UIOLEALoginScreen: native table 0x89db78, allocation 0xe8 bytes.
struct __attribute__((may_alias)) OnlineEALoginScreen {
    BaseScreen base;
    void* confirmationDialog;
    unsigned char unk_30;
    unsigned char exitConfirmed;
    unsigned char unk_32[2];
    SliderRowList choices;

    OnlineEALoginScreen* Initialize(void* setup);
    void Destroy();
    OnlineEALoginScreen* Delete(const volatile unsigned& flags);
    static OnlineEALoginScreen* Create(void* const volatile& setup);
    void HandleMessage(unsigned message, unsigned, unsigned, unsigned);
    void ResetLobbyMenu();
    void BuildChoiceRows();
    static void NFS_THISCALL PopulateChoices(OnlineEALoginScreen* self);

private:
    struct ChoicePopulation;
    void ResolveChoiceSources(ChoicePopulation& population);
    void PrepareChoiceRow(ChoicePopulation& population);
    void PublishChoiceRow(ChoicePopulation& population);

    enum class Credit { None, Base, Choices };
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseStage(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void HideUnavailableChoices();
    void ResetLoginState();
    void CloseConfirmation();
    void ConfirmExit();
    void PublishSelection();
    void PostSelection();
    void CompleteSelection();
    void* FindChoiceWidget(const char* format, unsigned number);
};

static_assert(sizeof(OnlineEALoginScreen) == 0xe8);
static_assert(offsetof(OnlineEALoginScreen, confirmationDialog) == 0x2c);
static_assert(offsetof(OnlineEALoginScreen, exitConfirmed) == 0x31);
static_assert(offsetof(OnlineEALoginScreen, choices) == 0x34);
static_assert(offsetof(OnlineEALoginScreen, choices) + offsetof(SliderRowList, selectedDatum) == 0x58);
static_assert(offsetof(OnlineEALoginScreen, choices) + offsetof(SliderRowList, inputMessage) == 0xdc);
static_assert(offsetof(OnlineEALoginScreen, choices) + offsetof(SliderRowList, unk_ac) == 0xe0);
} // namespace nfs::frontend
