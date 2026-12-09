#pragma once

#include "game/frontend/garage/customization_parts_screen.h"

namespace nfs::frontend {

// Native table 8B7FBC; factory 571A40 allocates the complete 0x1d0 image.
struct __attribute__((may_alias)) PartStyleSelectionScreen {
    CustomizationPartsScreen parts;
    int style;
    int rememberedPositions[4];

    PartStyleSelectionScreen* Initialize(const void* setup);
    void Destroy();
    PartStyleSelectionScreen* Delete(const volatile unsigned& flags);
    static PartStyleSelectionScreen* Create(const void* const volatile& setup);
    void Setup();
    void HandleMessage(const volatile unsigned* arguments);
    void StepStyle(int direction);
    void FillRows(void* const volatile& wanted);
    void RefreshHeader();

private:
    struct Lifetime;
    struct Allocation;
    struct CandidateRows;
    static void ConstructBody(void*);
    static void ReleaseBase(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    static void FillBody(void*);
    static void ReleaseCandidates(void*);
    void BindNavigationButtons(void* firstPackage);
    void RestoreStyle(void* selectedPart);
    void ChangeStyle(int oldStyle, int nextStyle);
    void RememberCurrentPosition();
    void SelectRememberedPosition(void* list);
    void ResetScroll(bool reset);
    void AppendCandidate(void* candidate);
    void PublishStyleCaption();
    void PublishSelectedPart(void* record);
    void HideEmptyDetails();
};
static_assert(sizeof(PartStyleSelectionScreen) == 0x1d0);
static_assert(offsetof(PartStyleSelectionScreen, style) == 0x1bc);
static_assert(offsetof(PartStyleSelectionScreen, rememberedPositions) == 0x1c0);

} // namespace nfs::frontend
