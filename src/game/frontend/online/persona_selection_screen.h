#pragma once

#include "game/frontend/screens/uiwidgetmenu.h"

namespace nfs::frontend {
// Factory 0x5540D0 allocates the complete 0x134-byte screen.
struct __attribute__((may_alias)) PersonaSelectionScreen {
    UIWidgetMenu menu;
    void* request;
    unsigned char naming;
    unsigned char selectionPending;
    unsigned char unk_12a[2];
    int requestStatus;
    void* lastPersona;

    PersonaSelectionScreen* Initialize(void* setup);
    void Destroy();
    PersonaSelectionScreen* Delete(const volatile unsigned& flags);
    static PersonaSelectionScreen* Create(void* const volatile& setup);
    void BuildPersonaRows();
    void HandleMessage(unsigned message, unsigned first, unsigned second,
                       volatile unsigned& third);

private:
    struct Construction;
    struct Allocation;
    struct RowConstruction;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void DestroyBody(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    static void ConstructRow(void* payload);
    static void ReleaseRow(void* payload);
    unsigned AppendPersona(bool existing, const char* name);
    void CancelRequest();
    void LeaveNaming();
    void DeletePersona(volatile unsigned& replyWord);
    void ClearBackingSelection();
    void SelectPersona();
    void BeginNaming();
    void Back();
    void ResetEditedName(void* target);
    void CreatePersona();
    void AdvanceAfterSelection();
    void RefreshSelectedPersona();
};
static_assert(sizeof(PersonaSelectionScreen) == 0x134);
static_assert(offsetof(PersonaSelectionScreen, request) == 0x124);
static_assert(offsetof(PersonaSelectionScreen, naming) == 0x128);
static_assert(offsetof(PersonaSelectionScreen, selectionPending) == 0x129);
static_assert(offsetof(PersonaSelectionScreen, requestStatus) == 0x12c);
static_assert(offsetof(PersonaSelectionScreen, lastPersona) == 0x130);
}  // namespace nfs::frontend
