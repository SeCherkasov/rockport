#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

#include <span>

namespace nfs::frontend {

struct LoadingTipDescriptor {
    const char* imageName;
    unsigned categoryMask;
    unsigned progressMask;
    unsigned flags;
};
static_assert(sizeof(LoadingTipDescriptor) == 16);
static_assert(offsetof(LoadingTipDescriptor, flags) == 12);

class LoadingTipCatalog final {
public:
    static LoadingTipDescriptor* ForNumber(int number);
    static std::span<const volatile LoadingTipDescriptor> Candidates();
};

// Observed screen prefix only; complete allocation and destruction remain
// with existing owners. A texture request borrows its hash cell until return.
struct LoadingTipPresentation {
    BaseScreen base;
    unsigned imageKey;
    int animationStartedAt;
    const LoadingTipDescriptor* tip;
    unsigned char imageReady;
    unsigned char unk_39;

    LoadingTipPresentation* Initialize(void* heldSubject, volatile unsigned& incoming);
    void RequestImage();
    static void OnTextureLoaded(void* ignoredContext);

private:
    void SelectTip(int number);
    void PublishLoadingState();
};
static_assert(offsetof(LoadingTipPresentation, imageKey) == 0x2c);
static_assert(offsetof(LoadingTipPresentation, animationStartedAt) == 0x30);
static_assert(offsetof(LoadingTipPresentation, tip) == 0x34);
static_assert(offsetof(LoadingTipPresentation, imageReady) == 0x38);
static_assert(offsetof(LoadingTipPresentation, unk_39) == 0x39);

}  // namespace nfs::frontend
